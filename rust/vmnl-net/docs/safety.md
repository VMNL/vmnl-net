# Safety and native limitations

This analysis applies to the bundled vmnl-net 0.3.0 sources.
Native implementation changes require a new review even if the public ABI is unchanged.
All native C/C++ files and headers are treated as read-only dependencies.

## Buffers

`Buffer` is the only owner of its `NonNull<VmnlNetBuffer>` and calls the matching native destroy function once.
It does not expose raw owning constructors or native handle mutation.
`Data<'a>` retains a shared buffer borrow and only yields slices of committed bytes.
`Prepared<'a>` retains an exclusive borrow and creates one `MaybeUninit<u8>` slice per native region.
Each region stays within one allocation, is non-null and disjoint from the other prepared regions, and is smaller than `isize::MAX`.
No slice spans separate chunks or the wrap of a ring.

Preparations expose exactly the requested byte count even when C returns a larger free region.
`append` copies initialized bytes into the entire exposed prefix and then commits it.
Advanced `commit` is unsafe: its caller must establish prefix initialization.
Its bound check rejects counts beyond the exposed reservation before entering C.
Dropping a preparation does not change the stored length; native allocation growth or compaction performed by preparation is retained.
No view survives a mutation or owner destruction through the safe API.

Descriptor acquisition starts with one view and doubles available descriptors until the complete requested range is described.
Each attempt starts at the original offset because the C API has no public chunk cursor.
The work is geometric, 1 + 2 + 4 + ... = O(number of views), rather than one full prefix search per yielded chunk.
Iteration over the captured descriptors is linear and does not call back into C.
This costs O(number of views) Rust metadata and does not copy the byte payload.
The benchmark includes descriptor acquisition, so it measures the traversal strategy rather than only iterating an already-built Rust vector.

## Static arithmetic audit

`src/buffer/dynamic/buffer_dynamic_prepare.c:8` computes `(size_t)((double)capacity * 1.5)`.
An out-of-range floating-to-integer conversion would be undefined behavior.
The overflow check at lines 23–25 protects `size + nbytes`, but does not independently bound that growth conversion.
This was identified statically; no deliberately invalid native state was constructed to trigger it.

`src/buffer/chunked/buffer_chunked_resize.c:11`, `:21` and `:23` add the original capacity and newly allocated chunk capacities without checked arithmetic.
Rounding a request near `SIZE_MAX` up to a complete chunk can wrap, so the loop may continue allocating instead of rejecting an unrepresentable capacity.
There is no multiplication in this growth loop.
The allocation size at line 12 adds a fixed chunk size to its metadata; for the bundled implementation's 16,384-byte chunks that addition is representable on all supported 64-bit targets.
These extreme-capacity risks were identified by static inspection, not reproduced.

The safe wrapper bounds requested capacities and resulting committed lengths to `MAX_CAPACITY = isize::MAX / 2`.
On supported 64-bit targets this leaves ample room for 1.5x dynamic growth and native chunk rounding.
When dynamic growth exceeds that request limit, a later allowed request cannot trigger further growth beyond the bound.
For chunked preparation, new capacity is bounded by the requested resulting length plus the unusable prefix of the first chunk and final chunk rounding.
Ring offsets plus lengths also remain representable.
This prevents the identified arithmetic hazards and keeps returned slice lengths representable without changing C.
The raw sys API retains the original caller obligations and offers no such bound.

## Context and callback ownership

`Context` owns both a native context and an `Rc<RefCell<Registry>>`.
Field order destroys registered timers before the native context.
The registry is private; safe user code cannot retain a strong registry reference outside callback control.
`NativeTimer` uniquely owns its C handle and keeps an immutable `Rc<Link>` allocated at a stable address.
C receives `Rc::as_ptr` as opaque data and never writes through it.
The link holds a weak registry reference and a copy of its timer ID, so it creates no reference-count cycle.

The trampoline upgrades and copies link information before invoking user code.
It does not access the link again after self-removal can free it.
The executing closure is taken out of its registry entry and owned by the dispatch function while called.
No registry `RefCell` guard spans user code or the native advance call.
No trampoline reconstructs a mutable `Context` reference.

Removing a timer invalidates its registry slot and immediately destroys/unlinks the C timer, including one on C's local expired list or periodic honeypot.
This preserves cancellation before another expired callback executes.
An executing closure stays owned locally; replaced and removed closures are retained until C has completely returned.
The wrapper drops retired registered callback captures outside C.
Replacing the currently executing closure does not overwrite its replacement when dispatch returns.

Timer IDs include a globally unique nonwrapping context identity, slot and generation.
Exhausted slot generations are retired instead of wrapping.
An intrusive free-slot chain in Rust metadata makes timer insertion and removal amortized constant-time without scanning all registered timers.
The private ID fields prevent fabrication through safe code.

## Context destruction and reentrance

`src/context/context_advance.c:25–34` may reinsert a periodic timer after its callback.
Calling the raw native context destroy function during that callback can free the list used by reinsertion.
The native public headers do not explicitly forbid this situation and the native implementation has no dispatch guard.
The wrapper does not expose context destruction or `advance_to` through `TimerControl`.
`advance_to` exclusively borrows its owner for the entire native call and has an additional defensive dispatch flag.
Context destruction thus occurs only after dispatch has returned.

The safe API restricts timers to their owning context.
The C API's ability to transfer a timer to a different context is available only through raw bindings; no unsafe ownership shortcut is exposed by the wrapper.
Callbacks must own their captures (`'static`), which may include thread-local `Rc` values.
All owners initially implement neither `Send` nor `Sync`.

## Panics

User callback execution is inside `catch_unwind`.
The first unwinding panic stops its timer and is retained in the registry.
Subsequent expired timers in that advance are stopped without calling their Rust closures.
C finishes traversing its local lists, the dispatch flag is reset, and the original panic resumes in Rust.
An outer trampoline catch handles unexpected internal unwinding failures as well.
Dispatch of an unregistered timer or a missing non-reentrant callback violates the native ownership contract and aborts before untrusted state can be reused.
A second internal panic while a payload is already retained aborts rather than risking an unwind across C.
Callback capture destructors execute after the native call and follow ordinary Rust unwinding rules, including possible abort on a destructor panic during unwinding.
With `panic = "abort"`, panics terminate the process and cannot be recovered.

## Time and errors

Timer start delays are relative to the last native advance, or the native creation reading before the first advance.
Explicit `Timestamp` values support simulated clocks; the wrapper does not silently substitute the system clock.
Conversions from `Duration::as_nanos()` reject values above `u64::MAX`.
`timer_remaining` checks activity before calling the C operation, which requires an active timer.
The context's `UINT64_MAX` no-deadline sentinel is disambiguated using registered activity when a real deadline at MAX is queried at timestamp zero.
All unknown native error codes remain intact in `Error(u32)`.
The native clock's platform assumptions and failure behavior are inherited from C.

## Global allocator

`allocator::set` is unsafe because Rust cannot enforce exclusion over raw C users or other languages in the same process.
No native object may be live and no thread may be using the library during replacement.
Callbacks must implement one compatible malloc/realloc/free family, stay callable, supply C alignment guarantees, handle null and allocation failure, be thread-safe when needed and never unwind.
No `GlobalAlloc` adapter is provided: C does not supply an old size or alignment to its deallocation callback.
Rust registry metadata and closure allocations use Rust's allocator; the native allocator only controls native memory.

## ABI and validation scope

Versioned bindings come only from existing public headers using bindgen and an in-memory translation unit.
Generated Rust assertions check native view size, alignment and offsets.
Rust tests independently check fixed integer widths, nullable callback representation, all 31 function signatures and runtime static linking.
Explicit regeneration checks include every integer macro value and catch changes to public declarations.
The 64-bit layout assertions are intentionally limited to the six supported native targets, with an explicit build error elsewhere.
Cross-platform CI is provided, but only platforms actually executed may be described as verified in the integration report.
