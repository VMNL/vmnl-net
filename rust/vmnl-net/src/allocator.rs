// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Explicitly unsafe configuration of the native global allocator.

use std::ffi::c_void;

/// A function implementing the C `malloc` contract, including its alignment.
pub type Allocate = unsafe extern "C" fn(usize) -> *mut c_void;
/// A function implementing the C `realloc` contract, including null input.
pub type Reallocate = unsafe extern "C" fn(*mut c_void, usize) -> *mut c_void;
/// A function implementing the C `free` contract, including null input.
pub type Deallocate = unsafe extern "C" fn(*mut c_void);

/// Replaces the allocator used by every native allocation.
///
/// # Safety
///
/// No native object may be alive and no other thread may be using the library,
/// including through raw bindings or another language. The functions must form
/// one compatible malloc/realloc/free family, remain valid for all future calls,
/// obey alignment and allocation-failure contracts, and be thread-safe when
/// different owners are used on different threads. They must not unwind or
/// reenter allocator configuration. Reallocation failure must preserve the old
/// allocation. Passing C's original allocator functions restores the defaults.
///
/// This does not install a Rust `GlobalAlloc` adapter: C's deallocation callback
/// provides no size or alignment with which to reconstruct a Rust `Layout`.
pub unsafe fn set(allocate: Allocate, reallocate: Reallocate, deallocate: Deallocate) {
    // SAFETY: the caller establishes the global exclusion and callback contracts.
    unsafe {
        vmnl_net_sys::vmnl_net_allocator_set(Some(allocate), Some(reallocate), Some(deallocate));
    }
}
