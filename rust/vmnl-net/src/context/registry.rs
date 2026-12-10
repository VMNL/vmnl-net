// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Native ownership, timer slots and immediate registry operations.

use super::{callback::trampoline, Callback, PanicPayload, TimerControl, TimerEvent, TimerId};
use crate::VMNLResult;
use crate::{duration_to_nanos, Error};
use std::{
    cell::RefCell,
    ffi::c_void,
    ptr::NonNull,
    rc::{Rc, Weak},
    time::Duration,
};
use vmnl_net_sys as sys;

pub(super) struct NativeContext(pub(super) NonNull<sys::VmnlNetContext>);
impl Drop for NativeContext {
    fn drop(&mut self) {
        // SAFETY: dispatch has ended and all owned timers have been destroyed.
        unsafe { sys::vmnl_net_context_destroy(self.0.as_ptr()) }
    }
}

pub(super) struct Registry {
    pub(super) identity: u64,
    pub(super) context: NonNull<sys::VmnlNetContext>,
    pub(super) slots: Vec<Slot>,
    pub(super) free_head: Option<usize>,
    pub(super) is_advancing: bool,
    pub(super) panic: Option<PanicPayload>,
    // User callback destructors run only after returning from native dispatch.
    pub(super) retired: Vec<Callback>,
}

pub(super) struct Slot {
    pub(super) generation: u64,
    pub(super) entry: Option<Entry>,
    pub(super) next_free: Option<usize>,
}

pub(super) struct Entry {
    // Native handle destruction precedes user-owned callback destruction.
    pub(super) native: NativeTimer,
    pub(super) callback: Option<Callback>,
}

pub(super) struct NativeTimer {
    pub(super) pointer: NonNull<sys::VmnlNetTimer>,
    pub(super) link: Rc<Link>,
}

impl Drop for NativeTimer {
    fn drop(&mut self) {
        // SAFETY: this is the only owner; C unlinks active and pending timers.
        // The link remains allocated until this Drop body has finished.
        unsafe { sys::vmnl_net_timer_destroy(self.pointer.as_ptr()) }
    }
}

pub(super) struct Link {
    pub(super) registry: Weak<RefCell<Registry>>,
    pub(super) id: TimerId,
}

impl Registry {
    pub(super) fn entry(&self, id: TimerId) -> VMNLResult<&Entry> {
        if id.context != self.identity {
            return Err(Error::INVALID_ARGUMENT);
        }
        self.slots
            .get(id.slot)
            .filter(|slot| slot.generation == id.generation)
            .and_then(|slot| slot.entry.as_ref())
            .ok_or(Error::INVALID_ARGUMENT)
    }

    pub(super) fn entry_mut(&mut self, id: TimerId) -> VMNLResult<&mut Entry> {
        if id.context != self.identity {
            return Err(Error::INVALID_ARGUMENT);
        }
        self.slots
            .get_mut(id.slot)
            .filter(|slot| slot.generation == id.generation)
            .and_then(|slot| slot.entry.as_mut())
            .ok_or(Error::INVALID_ARGUMENT)
    }
}

pub(super) fn create_timer<F>(
    registry_owner: &Rc<RefCell<Registry>>,
    callback: F,
) -> VMNLResult<TimerId>
where
    F: FnMut(&mut TimerControl<'_>, TimerEvent) + 'static,
{
    let mut registry = registry_owner.borrow_mut();
    let slot = if let Some(index) = registry.free_head {
        index
    } else {
        registry
            .slots
            .try_reserve(1)
            .map_err(|_| Error::NO_MEMORY)?;
        registry.slots.push(Slot {
            generation: 0,
            entry: None,
            next_free: None,
        });
        let index = registry.slots.len() - 1;
        registry.free_head = Some(index);
        index
    };
    let id = TimerId {
        context: registry.identity,
        slot,
        generation: registry.slots[slot].generation,
    };
    let callback: Callback = Box::new(callback);
    let link = Rc::new(Link {
        registry: Rc::downgrade(registry_owner),
        id,
    });
    let data = Rc::as_ptr(&link).cast_mut().cast::<c_void>();
    let mut error = 0;
    // SAFETY: trampoline has the exact C ABI; the shared Link stays at a stable
    // address until the native timer is unlinked and destroyed.
    let pointer = unsafe { sys::vmnl_net_timer_create(Some(trampoline), data, &raw mut error) };
    let pointer = NonNull::new(pointer).ok_or(Error::from_code(error))?;
    // Do not remove a free slot until native allocation has succeeded.
    registry.free_head = registry.slots[slot].next_free.take();
    registry.slots[slot].entry = Some(Entry {
        native: NativeTimer { pointer, link },
        callback: Some(callback),
    });
    Ok(id)
}

pub(super) fn start(
    registry: &Rc<RefCell<Registry>>,
    id: TimerId,
    timeout: Duration,
) -> VMNLResult<()> {
    let timeout = duration_to_nanos(timeout)?;
    let registry = registry.borrow();
    let entry = registry.entry(id)?;
    // SAFETY: both native handles are live and exclusively used on this thread.
    unsafe {
        sys::vmnl_net_timer_start(
            registry.context.as_ptr(),
            entry.native.pointer.as_ptr(),
            timeout,
        );
    };
    Ok(())
}

pub(super) fn stop(registry: &Rc<RefCell<Registry>>, id: TimerId) -> VMNLResult<bool> {
    let registry = registry.borrow();
    let entry = registry.entry(id)?;
    // SAFETY: C permits stopping active, pending and inactive timers in a callback.
    Ok(unsafe { sys::vmnl_net_timer_stop(entry.native.pointer.as_ptr()) })
}

pub(super) fn remove(registry: &Rc<RefCell<Registry>>, id: TimerId) -> VMNLResult<()> {
    let entry = {
        let mut registry = registry.borrow_mut();
        registry.entry(id)?;
        let free_head = registry.free_head;
        let slot = &mut registry.slots[id.slot];
        let mut entry = slot.entry.take().ok_or(Error::INVALID_ARGUMENT)?;
        // MAX generations are never reused: old IDs can never become valid again.
        slot.generation = slot.generation.saturating_add(1);
        if slot.generation != u64::MAX {
            slot.next_free = free_head;
            registry.free_head = Some(id.slot);
        }
        if registry.is_advancing {
            if let Some(callback) = entry.callback.take() {
                registry.retired.push(callback);
            }
        }
        entry
    };
    // Unlink C's pending timer immediately. Its callback payload is retained
    // until dispatch ends; the executing callback is owned by dispatch itself.
    drop(entry);
    Ok(())
}

pub(super) fn set_interval(
    registry: &Rc<RefCell<Registry>>,
    id: TimerId,
    interval: Duration,
) -> VMNLResult<()> {
    let interval = duration_to_nanos(interval)?;
    let registry = registry.borrow();
    let entry = registry.entry(id)?;
    // SAFETY: C permits changes to any live timer, including the executing one.
    unsafe { sys::vmnl_net_timer_set_interval(entry.native.pointer.as_ptr(), interval) };
    Ok(())
}

pub(super) fn set_callback(
    registry: &Rc<RefCell<Registry>>,
    id: TimerId,
    callback: Callback,
) -> VMNLResult<()> {
    let old = {
        let mut registry = registry.borrow_mut();
        let entry = registry.entry_mut(id)?;
        let data = Rc::as_ptr(&entry.native.link).cast_mut().cast::<c_void>();
        // SAFETY: replacing the Rust closure preserves the stable C link and ABI.
        unsafe {
            sys::vmnl_net_timer_set_callback(entry.native.pointer.as_ptr(), Some(trampoline), data);
        };
        let old = entry.callback.replace(callback);
        if registry.is_advancing {
            if let Some(old) = old {
                registry.retired.push(old);
            }
            None
        } else {
            old
        }
    };
    drop(old);
    Ok(())
}
