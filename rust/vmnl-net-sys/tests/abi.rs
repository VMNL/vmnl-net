// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Public ABI layout, calling-convention and static-link regression tests.

use std::{
    ffi::CStr,
    mem::{align_of, size_of},
};
use vmnl_net_sys::*;

#[test]
fn public_layout_and_types() {
    assert_eq!(size_of::<VmnlNetError>(), 4);
    assert_eq!(size_of::<VmnlNetBufferType>(), 4);
    assert_eq!(size_of::<VmnlNetTimerCallback>(), size_of::<usize>());
    assert_eq!(size_of::<VmnlNetAllocatorAllocate>(), size_of::<usize>());
    assert_eq!(size_of::<VmnlNetBufferView>(), 2 * size_of::<usize>());
    assert_eq!(align_of::<VmnlNetBufferView>(), align_of::<usize>());
    assert_eq!(std::mem::offset_of!(VmnlNetBufferView, data), 0);
    assert_eq!(
        std::mem::offset_of!(VmnlNetBufferView, size),
        size_of::<usize>()
    );
    let _: VmnlNetError = u32::MAX;
    let _: VmnlNetBufferType = u32::MAX;
    let _: VmnlNetTimerCallback = Some(callback);
    assert_eq!(VMNL_NET_SUCCESS, 0);
    assert_eq!(VMNL_NET_FSYSTEM, 42);
    assert_eq!(VMNL_NET_BUFFER_FLAT, 1);
    assert_eq!(VMNL_NET_BUFFER_CHUNKED, 4);
}

unsafe extern "C" fn callback(_: *mut VmnlNetTimer, _: u64, _: *mut std::ffi::c_void) {}

#[test]
fn all_31_public_signatures_use_the_c_abi() {
    use std::ffi::c_char;
    let _: unsafe extern "C" fn(
        VmnlNetAllocatorAllocate,
        VmnlNetAllocatorReallocate,
        VmnlNetAllocatorDeallocate,
    ) = vmnl_net_allocator_set;
    let _: unsafe extern "C" fn(u32) -> *const c_char = vmnl_net_error_as_string;
    let _: unsafe extern "C" fn(u32, usize, *mut u32) -> *mut VmnlNetBuffer =
        vmnl_net_buffer_create;
    let _: unsafe extern "C" fn(*const VmnlNetBuffer) -> usize = vmnl_net_buffer_size;
    let _: unsafe extern "C" fn(*const VmnlNetBuffer) -> usize = vmnl_net_buffer_capacity;
    let _: unsafe extern "C" fn(*const VmnlNetBuffer) -> bool = vmnl_net_buffer_is_empty;
    let _: unsafe extern "C" fn(*mut VmnlNetBuffer) = vmnl_net_buffer_clear;
    let _: unsafe extern "C" fn(*mut VmnlNetBuffer, usize, *mut u32) -> bool =
        vmnl_net_buffer_resize;
    let _: unsafe extern "C" fn(*mut VmnlNetBuffer, usize, *mut u32) -> bool =
        vmnl_net_buffer_shrink;
    let _: unsafe extern "C" fn(
        *mut VmnlNetBuffer,
        usize,
        *mut VmnlNetBufferView,
        *mut usize,
        *mut u32,
    ) -> bool = vmnl_net_buffer_prepare;
    let _: unsafe extern "C" fn(*mut VmnlNetBuffer, usize, *mut u32) -> bool =
        vmnl_net_buffer_commit;
    let _: unsafe extern "C" fn(
        *const VmnlNetBuffer,
        usize,
        *mut VmnlNetBufferView,
        *mut usize,
    ) -> usize = vmnl_net_buffer_data;
    let _: unsafe extern "C" fn(*mut VmnlNetBuffer, usize, *mut u32) -> bool =
        vmnl_net_buffer_consume;
    let _: unsafe extern "C" fn(*mut VmnlNetBuffer) = vmnl_net_buffer_destroy;
    let _: unsafe extern "C" fn() -> u64 = vmnl_net_clock_now;
    let _: unsafe extern "C" fn(u64) -> u64 = vmnl_net_clock_elapsed;
    let _: unsafe extern "C" fn(*mut u32) -> *mut VmnlNetContext = vmnl_net_context_create;
    let _: unsafe extern "C" fn(*const VmnlNetContext, u64) -> u64 = vmnl_net_context_remaining;
    let _: unsafe extern "C" fn(*mut VmnlNetContext, u64) = vmnl_net_context_advance;
    let _: unsafe extern "C" fn(*mut VmnlNetContext) = vmnl_net_context_destroy;
    let _: unsafe extern "C" fn(
        VmnlNetTimerCallback,
        *mut std::ffi::c_void,
        *mut u32,
    ) -> *mut VmnlNetTimer = vmnl_net_timer_create;
    let _: unsafe extern "C" fn(*const VmnlNetTimer) -> bool = vmnl_net_timer_is_active;
    let _: unsafe extern "C" fn(*const VmnlNetTimer) -> u64 = vmnl_net_timer_interval;
    let _: unsafe extern "C" fn(*const VmnlNetTimer, u64) -> u64 = vmnl_net_timer_remaining;
    let _: unsafe extern "C" fn(*mut VmnlNetTimer, VmnlNetTimerCallback, *mut std::ffi::c_void) =
        vmnl_net_timer_set_callback;
    let _: unsafe extern "C" fn(*mut VmnlNetTimer, u64) = vmnl_net_timer_set_interval;
    let _: unsafe extern "C" fn(*mut VmnlNetContext, *mut VmnlNetTimer, u64) = vmnl_net_timer_start;
    let _: unsafe extern "C" fn(*mut VmnlNetTimer) -> bool = vmnl_net_timer_stop;
    let _: unsafe extern "C" fn(*mut VmnlNetTimer) = vmnl_net_timer_destroy;
    let _: unsafe extern "C" fn() -> u32 = vmnl_net_version;
    let _: unsafe extern "C" fn() -> *const c_char = vmnl_net_version_string;
}

#[test]
fn statically_linked_library_version_and_errors() {
    // SAFETY: these functions have no caller-side pointer preconditions.
    unsafe {
        assert_eq!(vmnl_net_version(), 0x0000_0300);
        assert_eq!(
            CStr::from_ptr(vmnl_net_version_string()).to_bytes(),
            b"0.3.0"
        );
        assert_eq!(
            CStr::from_ptr(vmnl_net_error_as_string(u32::MAX)).to_bytes(),
            b"Unknown error"
        );
    }
}
