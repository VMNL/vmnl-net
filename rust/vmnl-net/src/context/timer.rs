// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Context-owned timer identifiers, events and callback control.

use super::{
    registry::{self, Registry},
    Callback,
};
use crate::VMNLResult;
use std::{cell::RefCell, rc::Rc, time::Duration};

/// A context identity, slot and generation identifying one owned timer.
///
/// Copying an ID does not copy ownership. Removed and foreign IDs are rejected;
/// a reused slot has a new generation. IDs cannot keep their context alive.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct TimerId {
    pub(super) context: u64,
    pub(super) slot: usize,
    pub(super) generation: u64,
}

/// Information passed to an expired timer's callback.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct TimerEvent {
    /// ID of the executing timer; it may be removed during the callback.
    pub id: TimerId,
    /// Time past its deadline. A periodic timer is called only once per advance.
    pub lateness: Duration,
}

/// Restricted access to timers during a callback.
///
/// Operations apply immediately, before the callback returns to C, so a pending
/// expired timer can be cancelled. This value cannot advance or destroy the
/// context, escape the callback, or transfer a timer to another context.
/// Native destruction is immediate; Rust callback destruction waits until the
/// native advance returns. No borrow of an executing callback is stored here.
pub struct TimerControl<'a> {
    pub(super) registry: &'a Rc<RefCell<Registry>>,
}

impl TimerControl<'_> {
    /// Starts/restarts a timer relative to the current advance's timestamp.
    ///
    /// Zero timeout waits for the next advance. Invalid IDs and excessive
    /// durations return `INVALID_ARGUMENT`.
    ///
    /// # Errors
    /// Returns [`crate::Error::INVALID_ARGUMENT`] for invalid IDs or excessive durations.
    pub fn start(&mut self, id: TimerId, timeout: Duration) -> VMNLResult<()> {
        registry::start(self.registry, id, timeout)
    }

    /// Stops an owned timer, returning whether it was active; rejects invalid IDs.
    ///
    /// # Errors
    /// Returns [`crate::Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn stop(&mut self, id: TimerId) -> VMNLResult<bool> {
        registry::stop(self.registry, id)
    }

    /// Removes a timer, including this callback's own or another pending timer.
    ///
    /// Invalid IDs return `INVALID_ARGUMENT`. The executing callback state stays
    /// alive until the native advance has returned, even after self-removal.
    ///
    /// # Errors
    /// Returns [`crate::Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn remove(&mut self, id: TimerId) -> VMNLResult<()> {
        registry::remove(self.registry, id)
    }

    /// Changes periodic interval without changing the next deadline; zero is one-shot.
    ///
    /// Invalid IDs and durations exceeding native nanoseconds are rejected.
    ///
    /// # Errors
    /// Returns [`crate::Error::INVALID_ARGUMENT`] for invalid IDs or excessive durations.
    pub fn set_interval(&mut self, id: TimerId, interval: Duration) -> VMNLResult<()> {
        registry::set_interval(self.registry, id, interval)
    }

    /// Replaces a callback; its old closure is released after native dispatch.
    ///
    /// Replacing the currently executing callback takes effect on its next call.
    /// Invalid IDs return `INVALID_ARGUMENT`.
    ///
    /// # Errors
    /// Returns [`crate::Error::INVALID_ARGUMENT`] for stale, removed or foreign IDs.
    pub fn set_callback<F>(&mut self, id: TimerId, callback: F) -> VMNLResult<()>
    where
        F: FnMut(&mut TimerControl<'_>, TimerEvent) + 'static,
    {
        let callback: Callback = Box::new(callback);
        registry::set_callback(self.registry, id, callback)
    }
}
