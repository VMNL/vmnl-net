// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Context-owned timers driven by application timestamps.
//!
//! A timeout counts from the last advance, or from context creation before the
//! first advance. Starting a timer never silently reads the wall or system clock.
//!

mod callback;
mod registry;
mod timer;

#[cfg(test)]
mod tests;

use crate::VMNLResult;
use registry::{NativeContext, Registry};
pub use timer::{TimerControl, TimerEvent, TimerId};

use crate::{Error, Timestamp};
use std::{
    any::Any,
    cell::RefCell,
    panic::resume_unwind,
    ptr::NonNull,
    rc::Rc,
    sync::atomic::{AtomicU64, Ordering},
    time::Duration,
};
use vmnl_net_sys as sys;

type Callback = Box<dyn FnMut(&mut TimerControl<'_>, TimerEvent)>;
type PanicPayload = Box<dyn Any + Send>;
static NEXT_CONTEXT: AtomicU64 = AtomicU64::new(1);

/// A thread-local owner of native timers and Rust callbacks.
///
/// `Drop` destroys its timers and their callbacks, then the native context.
/// Callback control never exposes this owner, so recursive advancement and
/// destruction during native dispatch cannot be expressed through the safe API.
///
/// ```compile_fail,E0277
/// fn require_send<T: Send>() {}
/// require_send::<vmnl_net::Context>();
/// ```
/// ```compile_fail,E0277
/// fn require_sync<T: Sync>() {}
/// require_sync::<vmnl_net::Context>();
/// ```
///
/// # Examples
/// ```
/// use vmnl_net::{Context, Timestamp};
/// use std::{cell::Cell, rc::Rc, time::Duration};
/// let mut context = Context::new()?;
/// context.advance_to(Timestamp::from_nanos(0))?;
/// let calls = Rc::new(Cell::new(0));
/// let counter = calls.clone();
/// let id = context.create_timer(move |control, event| {
///     counter.set(counter.get() + 1);
///     control.remove(event.id).unwrap();
/// })?;
/// context.start(id, Duration::from_nanos(10))?;
/// context.advance_to(Timestamp::from_nanos(10))?;
/// assert_eq!(calls.get(), 1);
/// # Ok::<(), vmnl_net::Error>(())
/// ```
///
/// Callback control cannot advance or destroy its context:
/// ```compile_fail,E0599
/// use vmnl_net::{Context, Timestamp};
/// let mut context = Context::new().unwrap();
/// context.create_timer(|control, _| {
///     control.advance_to(Timestamp::now());
/// }).unwrap();
/// ```
///
/// A callback cannot capture and destroy its borrowed context:
/// ```compile_fail
/// use vmnl_net::Context;
/// let mut context = Context::new().unwrap();
/// context.create_timer(move |_, _| drop(context));
/// ```
pub struct Context {
    // Field order matters: the registry and all timers are dropped before C's
    // context. Links contain Weak pointers, so they cannot keep a registry alive.
    registry: Rc<RefCell<Registry>>,
    native: NativeContext,
}

impl Context {
    /// Creates an empty context, reading its initial native clock value.
    ///
    /// Allocates native context and Rust registry state.
    ///
    /// Returns `NO_MEMORY` on allocation or identity-space exhaustion.
    ///
    /// # Errors
    /// Returns [`Error::NO_MEMORY`] if native allocation fails or the context
    /// identity space is exhausted.
    pub fn new() -> VMNLResult<Self> {
        let identity = NEXT_CONTEXT
            .fetch_update(Ordering::Relaxed, Ordering::Relaxed, |id| id.checked_add(1))
            .map_err(|_| Error::NO_MEMORY)?;
        let mut error = 0;
        // SAFETY: error is writable and construction has no other preconditions.
        let pointer = unsafe { sys::vmnl_net_context_create(&raw mut error) };
        let pointer = NonNull::new(pointer).ok_or(Error::from_code(error))?;
        let native = NativeContext(pointer);
        let registry = Rc::new(RefCell::new(Registry {
            identity,
            context: pointer,
            slots: Vec::new(),
            free_head: None,
            is_advancing: false,
            panic: None,
            retired: Vec::new(),
        }));
        Ok(Self { registry, native })
    }

    /// Creates an inactive one-shot timer with an owned `'static` callback.
    ///
    /// Allocates a native timer, stable callback link and owned callback storage.
    /// Registry storage grows as needed.
    ///
    /// The callback may capture owned values, including `Rc`. It receives limited
    /// control over timers in this context; no mutable Context reference is lent.
    /// Returns `NO_MEMORY` if native or registry allocation fails.
    ///
    /// # Errors
    /// Returns [`Error::NO_MEMORY`] if native or registry allocation fails.
    pub fn create_timer<F>(&mut self, callback: F) -> VMNLResult<TimerId>
    where
        F: FnMut(&mut TimerControl<'_>, TimerEvent) + 'static,
    {
        registry::create_timer(&self.registry, callback)
    }

    /// Starts or restarts a timer relative to the last advance, or context creation.
    ///
    /// Zero expires on the next advance. Native deadline addition saturates at
    /// `u64::MAX`. Invalid IDs and durations above `u64::MAX` nanoseconds are errors.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale/foreign IDs or a duration
    /// that exceeds the native nanosecond representation.
    pub fn start(&mut self, id: TimerId, timeout: Duration) -> VMNLResult<()> {
        registry::start(&self.registry, id, timeout)
    }

    /// Stops a timer, returning whether it was active; rejects invalid IDs.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn stop(&mut self, id: TimerId) -> VMNLResult<bool> {
        registry::stop(&self.registry, id)
    }

    /// Destroys a timer and invalidates its ID; rejects stale or foreign IDs.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn remove(&mut self, id: TimerId) -> VMNLResult<()> {
        registry::remove(&self.registry, id)
    }

    /// Sets the periodic interval; zero selects a one-shot timer.
    ///
    /// The current deadline does not change. Invalid IDs and excessive durations
    /// return `INVALID_ARGUMENT`.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for invalid IDs or excessive durations.
    pub fn set_interval(&mut self, id: TimerId, interval: Duration) -> VMNLResult<()> {
        registry::set_interval(&self.registry, id, interval)
    }

    /// Replaces an owned callback, dropping the old one outside native dispatch.
    ///
    /// Invalid timer IDs return `INVALID_ARGUMENT`.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn set_callback<F>(&mut self, id: TimerId, callback: F) -> VMNLResult<()>
    where
        F: FnMut(&mut TimerControl<'_>, TimerEvent) + 'static,
    {
        registry::set_callback(&self.registry, id, Box::new(callback))
    }

    /// Reports whether the timer is active; rejects invalid IDs.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn is_active(&self, id: TimerId) -> VMNLResult<bool> {
        let registry = self.registry.borrow();
        let entry = registry.entry(id)?;
        // SAFETY: a live registered timer is borrowed for this call.
        Ok(unsafe { sys::vmnl_net_timer_is_active(entry.native.pointer.as_ptr()) })
    }

    /// Returns a timer's configured interval, or zero for a one-shot timer.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn interval(&self, id: TimerId) -> VMNLResult<Duration> {
        let registry = self.registry.borrow();
        let entry = registry.entry(id)?;
        // SAFETY: the timer is live; interval is readable even while inactive.
        Ok(Duration::from_nanos(unsafe {
            sys::vmnl_net_timer_interval(entry.native.pointer.as_ptr())
        }))
    }

    /// Returns a timer's remaining duration, or `None` if it is inactive.
    ///
    /// Invalid IDs are errors. Expired active timers return a zero duration.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    /// An inactive timer is represented by `None`, not an error.
    pub fn timer_remaining(&self, id: TimerId, now: Timestamp) -> VMNLResult<Option<Duration>> {
        let registry = self.registry.borrow();
        let entry = registry.entry(id)?;
        // SAFETY: remaining is called only after checking C's active precondition.
        unsafe {
            if !sys::vmnl_net_timer_is_active(entry.native.pointer.as_ptr()) {
                return Ok(None);
            }
            Ok(Some(Duration::from_nanos(sys::vmnl_net_timer_remaining(
                entry.native.pointer.as_ptr(),
                now.as_nanos(),
            ))))
        }
    }

    /// Returns the next deadline's remaining duration, or `None` with no active timer.
    #[must_use]
    pub fn remaining(&self, now: Timestamp) -> Option<Duration> {
        // SAFETY: native context remains live and shared throughout this call.
        let nanos =
            unsafe { sys::vmnl_net_context_remaining(self.native.0.as_ptr(), now.as_nanos()) };
        if nanos == u64::MAX {
            // At timestamp zero a real deadline at MAX is indistinguishable
            // from C's no-timer sentinel. Consult registered activity in that case.
            let registry = self.registry.borrow();
            let has_active_timer = registry
                .slots
                .iter()
                .filter_map(|slot| slot.entry.as_ref())
                .any(|entry| {
                    // SAFETY: each entry owns a live timer.
                    unsafe { sys::vmnl_net_timer_is_active(entry.native.pointer.as_ptr()) }
                });
            if !has_active_timer {
                return None;
            }
        }
        Some(Duration::from_nanos(nanos))
    }

    /// Calls expired timers once each, in native deadline/start order.
    ///
    /// Callback operations take effect before each callback returns to C. A timer
    /// restarted by a callback waits until the next advance, even with timeout zero.
    /// Removing or replacing callbacks may grow temporary retirement storage.
    /// Recursive dispatch is unavailable through callback control and is rejected
    /// defensively with `INVALID_ARGUMENT` if already in progress.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] if native dispatch is already in progress.
    ///
    /// # Panics
    ///
    /// With unwinding enabled, a callback panic is retained, its timer is stopped,
    /// subsequent callbacks in this advance are stopped without invocation, and
    /// the original panic resumes after C has returned. Retired callback state is
    /// released outside C. Callback destructors follow ordinary Rust panic rules.
    /// `panic = "abort"` cannot be recovered and terminates the process.
    pub fn advance_to(&mut self, now: Timestamp) -> VMNLResult<()> {
        {
            let mut registry = self.registry.borrow_mut();
            if registry.is_advancing {
                return Err(Error::INVALID_ARGUMENT);
            }
            registry.is_advancing = true;
        }
        // No RefCell guard or Rust reference into the registry is held across
        // this call. Trampolines use Rc/RefCell, never a second &mut Context.
        // SAFETY: &mut self keeps the native owner live, exclusive and on-thread.
        unsafe { sys::vmnl_net_context_advance(self.native.0.as_ptr(), now.as_nanos()) };
        let (panic, retired) = {
            let mut registry = self.registry.borrow_mut();
            registry.is_advancing = false;
            (registry.panic.take(), std::mem::take(&mut registry.retired))
        };
        if let Some(payload) = panic {
            resume_unwind(payload);
        }
        drop(retired);
        Ok(())
    }
}
