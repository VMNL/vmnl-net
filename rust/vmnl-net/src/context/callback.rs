// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Panic-contained native timer dispatch with independently owned callbacks.

use super::{
    registry::{Link, Registry},
    TimerControl, TimerEvent, TimerId,
};
use std::{
    cell::RefCell,
    ffi::c_void,
    panic::{catch_unwind, AssertUnwindSafe},
    rc::Rc,
    time::Duration,
};
use vmnl_net_sys as sys;

pub(super) unsafe extern "C" fn trampoline(
    _: *mut sys::VmnlNetTimer,
    lateness: u64,
    data: *mut c_void,
) {
    // SAFETY: C holds the Link of a live timer at entry. Clone its registry and
    // copy its ID before user code can remove that timer and free the Link.
    let (registry, id) = unsafe {
        let link = &*data.cast::<Link>();
        let Some(registry) = link.registry.upgrade() else {
            std::process::abort()
        };
        (registry, link.id)
    };
    let outcome = catch_unwind(AssertUnwindSafe(|| dispatch(&registry, id, lateness)));
    if let Err(payload) = outcome {
        let mut registry = registry.borrow_mut();
        if registry.panic.is_some() {
            std::process::abort();
        }
        if let Ok(entry) = registry.entry(id) {
            // SAFETY: stop only if the callback did not already remove its timer.
            unsafe { sys::vmnl_net_timer_stop(entry.native.pointer.as_ptr()) };
        }
        registry.panic = Some(payload);
    }
}

fn dispatch(registry: &Rc<RefCell<Registry>>, id: TimerId, lateness: u64) {
    let mut callback = {
        let mut state = registry.borrow_mut();
        if state.panic.is_some() {
            if let Ok(entry) = state.entry(id) {
                // SAFETY: no user callback is invoked after the first panic.
                unsafe { sys::vmnl_net_timer_stop(entry.native.pointer.as_ptr()) };
            }
            return;
        }
        // C only dispatches registered timers, and callback control cannot
        // reenter dispatch. A violation means the FFI state cannot be trusted.
        let Ok(entry) = state.entry_mut(id) else {
            std::process::abort()
        };
        let Some(callback) = entry.callback.take() else {
            std::process::abort()
        };
        callback
    };
    // The closure is owned locally, not borrowed from an entry which user code
    // may remove or replace. No registry borrow spans arbitrary user code.
    let mut control = TimerControl { registry };
    let outcome = catch_unwind(AssertUnwindSafe(|| {
        callback(
            &mut control,
            TimerEvent {
                id,
                lateness: Duration::from_nanos(lateness),
            },
        );
    }));
    let mut state = registry.borrow_mut();
    match state.entry_mut(id) {
        Ok(entry) if entry.callback.is_none() => entry.callback = Some(callback),
        _ => state.retired.push(callback),
    }
    if let Err(payload) = outcome {
        if let Ok(entry) = state.entry(id) {
            // SAFETY: removing it from the periodic honeypot prevents rearming.
            unsafe { sys::vmnl_net_timer_stop(entry.native.pointer.as_ptr()) };
        }
        state.panic = Some(payload);
    }
}
