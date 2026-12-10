// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! An isolated test process for global allocator replacement and native failures.

#![allow(
    clippy::unwrap_used,
    reason = "test assertions deliberately fail on unexpected results; panic cases exercise FFI containment"
)]

use std::{
    ffi::c_void,
    ptr,
    sync::atomic::{AtomicBool, AtomicUsize, Ordering},
};
use vmnl_net::{
    allocator,
    buffer::{Buffer, BufferKind},
    Context, Error,
};

unsafe extern "C" {
    fn malloc(size: usize) -> *mut c_void;
    fn realloc(pointer: *mut c_void, size: usize) -> *mut c_void;
    fn free(pointer: *mut c_void);
}

static FAIL: AtomicBool = AtomicBool::new(false);
static LIVE: AtomicUsize = AtomicUsize::new(0);

unsafe extern "C" fn allocate(size: usize) -> *mut c_void {
    if FAIL.load(Ordering::Relaxed) {
        return ptr::null_mut();
    }
    // SAFETY: forwarding the same malloc contract.
    let pointer = unsafe { malloc(size) };
    if !pointer.is_null() {
        LIVE.fetch_add(1, Ordering::Relaxed);
    }
    pointer
}

unsafe extern "C" fn reallocate(pointer: *mut c_void, size: usize) -> *mut c_void {
    if FAIL.load(Ordering::Relaxed) {
        return ptr::null_mut();
    }
    // SAFETY: pointer was allocated by this malloc/realloc family.
    let new_pointer = unsafe { realloc(pointer, size) };
    if !new_pointer.is_null() && pointer.is_null() {
        LIVE.fetch_add(1, Ordering::Relaxed);
    }
    new_pointer
}

unsafe extern "C" fn deallocate(pointer: *mut c_void) {
    if !pointer.is_null() {
        LIVE.fetch_sub(1, Ordering::Relaxed);
    }
    // SAFETY: matches the allocating family; null is accepted.
    unsafe { free(pointer) };
}

struct Reset;
impl Drop for Reset {
    fn drop(&mut self) {
        FAIL.store(false, Ordering::Relaxed);
        // SAFETY: every owner was declared after this guard and is now dropped.
        // This executable has a single test; no other thread calls the library.
        unsafe { allocator::set(malloc, realloc, free) };
    }
}

#[test]
fn allocation_failure_preserves_owners_and_all_allocations_are_released() {
    // SAFETY: this test is the only library user in its executable; no objects
    // exist. These thread-safe callbacks forward one compatible allocator family.
    unsafe { allocator::set(allocate, reallocate, deallocate) };
    let _reset = Reset;
    FAIL.store(true, Ordering::Relaxed);
    assert!(matches!(Context::new(), Err(Error::NO_MEMORY)));
    for kind in [
        BufferKind::Flat,
        BufferKind::Ring,
        BufferKind::Dynamic,
        BufferKind::Chunked,
    ] {
        assert!(matches!(Buffer::new(kind, 16), Err(Error::NO_MEMORY)));
    }
    FAIL.store(false, Ordering::Relaxed);
    {
        let mut context = Context::new().unwrap();
        FAIL.store(true, Ordering::Relaxed);
        assert_eq!(context.create_timer(|_, _| {}), Err(Error::NO_MEMORY));
        FAIL.store(false, Ordering::Relaxed);
        context.create_timer(|_, _| {}).unwrap();
        for kind in [BufferKind::Ring, BufferKind::Dynamic, BufferKind::Chunked] {
            let mut buffer = Buffer::new(kind, 16).unwrap();
            buffer.append(b"hello").unwrap();
            FAIL.store(true, Ordering::Relaxed);
            assert_eq!(buffer.resize(100_000), Err(Error::NO_MEMORY));
            assert_eq!(
                buffer
                    .data(0)
                    .unwrap()
                    .flatten()
                    .copied()
                    .collect::<Vec<_>>(),
                b"hello"
            );
            FAIL.store(false, Ordering::Relaxed);
        }
    }
    assert_eq!(LIVE.load(Ordering::Relaxed), 0);
}
