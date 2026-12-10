# Rust integration

The workspace provides `vmnl-net-sys` and `vmnl-net` for the implemented native API: 31 functions across version, errors, allocator, clock, buffers, context and timers.
Sockets, TCP, UDP and polling are not implemented in this native revision.

## Layout and publication

The workspace and `vmnl-net-sys` manifest are at the repository root.
Its Rust build script, bindings, generator and tests live in `rust/vmnl-net-sys/`.
The safe crate lives in `rust/vmnl-net/`.
This layout lets Cargo bundle the existing native sources without copying, moving or editing any C/header file.
Neither published crate reads files from outside its package; Cargo removes the development dependency path when packaging the wrapper.
All native compilation and installation output goes to Cargo's `OUT_DIR`.

The native library is statically linked and fixed to version 0.3.0.
There is no implicit download of native sources or system-library fallback.
The supported targets are Linux, macOS and Windows on x86_64 and aarch64.
The Rust minimum version is 1.85, and CMake >= 3.28 plus a native C11 toolchain is required.

## Coding standard

Maintained Rust follows VMNL graphics conventions: focused private modules, a public facade, shared workspace metadata and lint policy, SPDX headers and local `SAFETY` invariants.
The native error representation and C ABI are preserved; no Vulkan or GLFW dependency is introduced.
`Error(u32)` remains the network error type because unknown backend codes must be preserved; graphics-specific error variants are not imported.
The workspace uses Rust 2021 formatting while retaining the supported Rust 1.85 minimum.
The public facade reexports `Context`, `TimerId`, `Timestamp`, `Version`, `Error` and `VMNLResult`, alongside the buffer API.
Internal context, time, version and error modules are private; consumers import their types from the crate root.

## Commands

Run applicable completion checks in the order below, mirroring the graphics contribution workflow.
The API-book generator, GLFW and GPU checks from the sibling repository do not apply to this independent headless C integration.
Run these commands from the repository root:

```sh
cargo build --workspace --all-targets --locked
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --all-features --locked -- -D warnings
cargo test --workspace --doc --locked
RUSTDOCFLAGS="-D warnings" cargo doc --workspace --all-features --no-deps --locked
cargo run -p vmnl-net-sys --features generate-bindings --bin generate-bindings --locked -- --check
cargo test --workspace --lib --locked
cargo test -p vmnl-net-sys --test abi --locked
cargo test -p vmnl-net --test allocator --test buffers --test foundations --test timers --locked
python rust/tools/verify_packages.py
```

The optional traversal benchmark runs separately:

```sh
cargo bench -p vmnl-net --bench chunked_traversal --locked
```

Set `CMAKE` to the CMake executable if the default is older than 3.28.
The build script checks its version before configuring the native library and reports the required version explicitly.

Normal builds use versioned bindings and do not require libclang.
Regenerate with libclang installed:

```sh
cargo run -p vmnl-net-sys --features generate-bindings --bin generate-bindings
cargo run -p vmnl-net-sys --features generate-bindings --bin generate-bindings -- --check
```

The generator is pinned to bindgen 0.72.1 and uses only installed public headers.
It passes `vmnl_net_.*`, `VmnlNet.*` and `VMNL_NET_.*` allowlists.
It creates its translation unit in memory, including typed projections of integer macros that bindgen cannot evaluate directly.
Clang evaluates the original macro values and widths; no numeric definitions are maintained by hand.
Only Rust binding output is written.
Rustfmt 1.93.1 is used in CI for reproducible formatting.
Generated declarations are exempt from handwritten naming, documentation and style lints within their private module; they are not edited by hand.
Intentional assertion failures and panic-containment scenarios are exempt only within test modules.
Build-script and verification-tool stdout are explicitly scoped exceptions because their protocols require output.

CI tests all six OS/architecture combinations used by the existing C workflow.
Bindings are regenerated and compared on all six runners, with matching native Rust and Python/libclang architectures selected explicitly.
The existing C workflow continues to run native C tests independently.
The MSRV is checked separately.
CI configuration does not imply these remote jobs have already run for this change.

## Isolated archives

`verify_packages.py` creates both Cargo archives, extracts them in a temporary directory outside the checkout and runs their tests.
Because the sys crate has not yet been published, the extracted wrapper uses a local Cargo patch pointing only to the extracted sys archive.
This checks source inclusion, CMake installation, static linking, unit tests and doctests without a parent-checkout dependency.
It does not publish or upload anything.

Cargo 1.93.1 reports an internal temporary-registry checksum error when directly verifying both unpublished workspace packages together.
The script uses `cargo package --no-verify` followed by the isolated builds to avoid that toolchain bug without skipping build verification.
Publication order is `vmnl-net-sys`, then `vmnl-net`, once the sys release is available in the selected registry.

## Public Rust API

- `Error` preserves every `u32` code and implements `Display`, `Debug` and `std::error::Error`.
- `Version` has const component extraction and an immutable native version string.
- `Timestamp` is distinct from `Duration`; duration conversion checks the `u128` nanosecond result before converting to `u64`.
- `allocator::set` is unsafe and preserves the native allocator's global exclusion requirements.
- `Buffer` selects flat, ring, dynamic or chunked storage through `BufferKind` or named constructors.
- `Data` iterates borrowed initialized regions; `Prepared` exclusively lends uninitialized regions as `MaybeUninit<u8>`.
- `Context` owns timers, identified by context identity, slot and generation through `TimerId`.
- `TimerControl` performs immediate timer operations during a callback without exposing the owner or recursive dispatch.

See the safe crate's [safety analysis](../rust/vmnl-net/docs/safety.md) for ownership proofs, inherited limitations and the static native arithmetic audit.
