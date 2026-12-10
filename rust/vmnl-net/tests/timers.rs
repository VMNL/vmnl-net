// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Timer lifetime, callback and panic integration tests.
#![allow(
    clippy::unwrap_used,
    clippy::panic,
    reason = "test assertions deliberately fail on unexpected results; panic cases exercise FFI containment"
)]

use std::{
    cell::{Cell, RefCell},
    panic::{catch_unwind, AssertUnwindSafe},
    rc::Rc,
    time::Duration,
};
use vmnl_net::{Context, Error, Timestamp};

fn timestamp(n: u64) -> Timestamp {
    Timestamp::from_nanos(n)
}
fn nanos(n: u64) -> Duration {
    Duration::from_nanos(n)
}
fn context() -> Context {
    let mut context = Context::new().unwrap();
    context.advance_to(timestamp(100)).unwrap();
    context
}

struct PanicOnDrop;
impl Drop for PanicOnDrop {
    fn drop(&mut self) {
        panic!("retired state destructor");
    }
}

#[test]
fn start_stop_remaining_and_last_advance_convention() {
    let mut context = context();
    assert_eq!(context.remaining(timestamp(100)), None);
    let id = context.create_timer(|_, _| {}).unwrap();
    assert!(!context.is_active(id).unwrap());
    assert_eq!(context.timer_remaining(id, timestamp(100)), Ok(None));
    context.start(id, nanos(10)).unwrap();
    assert_eq!(context.remaining(timestamp(100)), Some(nanos(10)));
    assert_eq!(
        context.timer_remaining(id, timestamp(110)),
        Ok(Some(Duration::ZERO))
    );
    assert!(context.stop(id).unwrap());
    assert!(!context.stop(id).unwrap());
    context.advance_to(timestamp(200)).unwrap();
    context.start(id, nanos(7)).unwrap();
    assert_eq!(
        context.timer_remaining(id, timestamp(200)),
        Ok(Some(nanos(7)))
    );
    assert_eq!(
        context.start(id, Duration::from_secs(u64::MAX)),
        Err(Error::INVALID_ARGUMENT)
    );
    assert_eq!(
        context.set_interval(id, Duration::from_secs(u64::MAX)),
        Err(Error::INVALID_ARGUMENT)
    );
}

#[test]
fn periodic_timer_keeps_phase_and_calls_once_when_late() {
    let calls = Rc::new(RefCell::new(Vec::new()));
    let output = calls.clone();
    let mut context = context();
    let id = context
        .create_timer(move |_, event| output.borrow_mut().push(event.lateness))
        .unwrap();
    context.set_interval(id, nanos(50)).unwrap();
    assert_eq!(context.interval(id), Ok(nanos(50)));
    context.start(id, nanos(100)).unwrap();
    context.advance_to(timestamp(320)).unwrap();
    assert_eq!(*calls.borrow(), [nanos(120)]);
    assert_eq!(
        context.timer_remaining(id, timestamp(320)),
        Ok(Some(nanos(30)))
    );
    context.advance_to(timestamp(350)).unwrap();
    assert_eq!(*calls.borrow(), [nanos(120), Duration::ZERO]);
}

#[test]
fn pending_expired_timer_is_removed_before_c_reaches_it() {
    let mut context = context();
    let target = Rc::new(Cell::new(None));
    let target_in_callback = target.clone();
    let first = context
        .create_timer(move |control, _| {
            control.remove(target_in_callback.get().unwrap()).unwrap();
        })
        .unwrap();
    let calls = Rc::new(Cell::new(0));
    let counter = calls.clone();
    let second = context
        .create_timer(move |_, _| counter.set(counter.get() + 1))
        .unwrap();
    target.set(Some(second));
    context.start(first, nanos(1)).unwrap();
    context.start(second, nanos(2)).unwrap();
    context.advance_to(timestamp(110)).unwrap();
    assert_eq!(calls.get(), 0);
    assert_eq!(context.is_active(second), Err(Error::INVALID_ARGUMENT));
}

struct DropProbe(Rc<Cell<bool>>);
impl Drop for DropProbe {
    fn drop(&mut self) {
        self.0.set(true);
    }
}

#[test]
fn self_removal_keeps_capture_alive_until_after_dispatch() {
    for is_periodic in [false, true] {
        let mut context = context();
        let dropped = Rc::new(Cell::new(false));
        let probe = DropProbe(dropped.clone());
        let during = dropped.clone();
        let id = context
            .create_timer(move |control, event| {
                let _keep_entire_capture = &probe;
                control.remove(event.id).unwrap();
                assert!(!during.get());
            })
            .unwrap();
        if is_periodic {
            context.set_interval(id, nanos(1)).unwrap();
        }
        context.start(id, nanos(1)).unwrap();
        context.advance_to(timestamp(110)).unwrap();
        assert!(dropped.get());
        assert_eq!(context.stop(id), Err(Error::INVALID_ARGUMENT));
    }
}

#[test]
fn zero_timeout_restart_waits_until_next_advance_and_interval_can_change() {
    let mut context = context();
    let calls = Rc::new(Cell::new(0));
    let counter = calls.clone();
    let id = context
        .create_timer(move |control, event| {
            counter.set(counter.get() + 1);
            control.set_interval(event.id, nanos(99)).unwrap();
            control.start(event.id, Duration::ZERO).unwrap();
        })
        .unwrap();
    context.start(id, nanos(1)).unwrap();
    context.advance_to(timestamp(110)).unwrap();
    assert_eq!(calls.get(), 1);
    assert_eq!(context.interval(id), Ok(nanos(99)));
    context.advance_to(timestamp(110)).unwrap();
    assert_eq!(calls.get(), 2);
}

#[test]
fn callback_can_stop_itself_and_other_pending_timer() {
    let mut context = context();
    let target = Rc::new(Cell::new(None));
    let other = target.clone();
    let first = context
        .create_timer(move |control, event| {
            assert!(control.stop(event.id).unwrap());
            assert!(control.stop(other.get().unwrap()).unwrap());
        })
        .unwrap();
    let second = context
        .create_timer(|_, _| panic!("cancelled timer must not execute"))
        .unwrap();
    target.set(Some(second));
    context.set_interval(first, nanos(1)).unwrap();
    context.start(first, nanos(1)).unwrap();
    context.start(second, nanos(2)).unwrap();
    context.advance_to(timestamp(110)).unwrap();
    assert!(!context.is_active(first).unwrap());
    assert!(!context.is_active(second).unwrap());
}

#[test]
fn stale_foreign_and_reused_ids_are_rejected() {
    let mut context = context();
    let old = context.create_timer(|_, _| {}).unwrap();
    let mut foreign = Context::new().unwrap();
    assert_eq!(foreign.start(old, nanos(1)), Err(Error::INVALID_ARGUMENT));
    context.remove(old).unwrap();
    let new = context.create_timer(|_, _| {}).unwrap();
    assert_ne!(old, new);
    assert_eq!(context.start(old, nanos(1)), Err(Error::INVALID_ARGUMENT));
    assert_eq!(context.remove(old), Err(Error::INVALID_ARGUMENT));
    context.start(new, nanos(1)).unwrap();
    assert!(context.is_active(new).unwrap());
}

#[test]
fn callback_replacement_during_its_execution_is_used_next_time() {
    let mut context = context();
    let calls = Rc::new(Cell::new(0));
    let output = calls.clone();
    let id = context
        .create_timer(move |control, event| {
            let next_output = output.clone();
            control
                .set_callback(event.id, move |_, _| next_output.set(42))
                .unwrap();
            control.start(event.id, Duration::ZERO).unwrap();
        })
        .unwrap();
    context.start(id, Duration::ZERO).unwrap();
    context.advance_to(timestamp(100)).unwrap();
    assert_eq!(calls.get(), 0);
    context.advance_to(timestamp(100)).unwrap();
    assert_eq!(calls.get(), 42);
    context.set_callback(id, |_, _| {}).unwrap();
}

#[test]
fn panic_is_resumed_in_rust_after_c_returns_and_context_remains_usable() {
    let mut context = context();
    let first = context
        .create_timer(|_, _| panic!("callback panic"))
        .unwrap();
    let calls = Rc::new(Cell::new(0));
    let counter = calls.clone();
    let second = context
        .create_timer(move |_, _| counter.set(counter.get() + 1))
        .unwrap();
    context.set_interval(first, nanos(1)).unwrap();
    context.start(first, nanos(1)).unwrap();
    context.start(second, nanos(2)).unwrap();
    let result = catch_unwind(AssertUnwindSafe(|| context.advance_to(timestamp(110))));
    let payload = result.unwrap_err();
    assert_eq!(payload.downcast_ref::<&str>(), Some(&"callback panic"));
    assert!(!context.is_active(first).unwrap());
    assert!(!context.is_active(second).unwrap());
    assert_eq!(calls.get(), 0);
    context.remove(first).unwrap();
    context.start(second, Duration::ZERO).unwrap();
    context.advance_to(timestamp(110)).unwrap();
    assert_eq!(calls.get(), 1);
}

#[test]
fn self_removal_then_panic_and_panicking_destructor_stay_outside_c() {
    let mut context = context();
    let id = context
        .create_timer(|control, event| {
            control.remove(event.id).unwrap();
            panic!("removed callback");
        })
        .unwrap();
    context.start(id, Duration::ZERO).unwrap();
    assert!(catch_unwind(AssertUnwindSafe(|| context.advance_to(timestamp(100)))).is_err());
    let probe = PanicOnDrop;
    let id = context
        .create_timer(move |control, event| {
            let _capture = &probe;
            control.remove(event.id).unwrap();
        })
        .unwrap();
    context.start(id, Duration::ZERO).unwrap();
    assert!(catch_unwind(AssertUnwindSafe(|| context.advance_to(timestamp(100)))).is_err());
    context.advance_to(timestamp(100)).unwrap();
}

#[test]
fn context_destruction_releases_active_and_inactive_callbacks() {
    let active = Rc::new(Cell::new(false));
    let inactive = Rc::new(Cell::new(false));
    {
        let mut context = context();
        let probe = DropProbe(active.clone());
        let id = context
            .create_timer(move |_, _| {
                let _capture = &probe;
            })
            .unwrap();
        context.start(id, nanos(1)).unwrap();
        let probe = DropProbe(inactive.clone());
        context
            .create_timer(move |_, _| {
                let _capture = &probe;
            })
            .unwrap();
    }
    assert!(active.get() && inactive.get());
}

#[test]
fn deadline_max_is_not_confused_with_no_active_timers() {
    let mut context = context();
    context.advance_to(timestamp(0)).unwrap();
    let id = context.create_timer(|_, _| {}).unwrap();
    context.start(id, nanos(u64::MAX)).unwrap();
    assert_eq!(context.remaining(timestamp(0)), Some(nanos(u64::MAX)));
    context.stop(id).unwrap();
    assert_eq!(context.remaining(timestamp(0)), None);
}

#[test]
fn same_deadlines_keep_start_order_and_one_shots_expire_before_callback() {
    let mut context = context();
    let order = Rc::new(RefCell::new(Vec::new()));
    let mut ids = Vec::new();
    for label in [1, 2, 3] {
        let output = order.clone();
        ids.push(
            context
                .create_timer(move |control, event| {
                    // Native one-shot timers have already become inactive.
                    assert!(!control.stop(event.id).unwrap());
                    output.borrow_mut().push(label);
                })
                .unwrap(),
        );
    }
    for index in [2, 0, 1] {
        context.start(ids[index], nanos(5)).unwrap();
    }
    context.advance_to(timestamp(105)).unwrap();
    assert_eq!(*order.borrow(), [3, 1, 2]);
}

#[test]
fn timers_start_from_creation_before_first_advance() {
    let before = Timestamp::now();
    let mut context = Context::new().unwrap();
    let after = Timestamp::now();
    let id = context.create_timer(|_, _| {}).unwrap();
    let timeout = nanos(1_000_000_000);
    context.start(id, timeout).unwrap();
    let remaining = context.timer_remaining(id, before).unwrap().unwrap();
    assert!(remaining >= timeout);
    assert!(remaining <= timeout + after.duration_since(before));
}

#[test]
fn a_callback_can_change_interval_without_restarting_the_deadline() {
    let mut context = context();
    let calls = Rc::new(Cell::new(0));
    let output = calls.clone();
    let id = context
        .create_timer(move |control, event| {
            output.set(output.get() + 1);
            control.set_interval(event.id, nanos(7)).unwrap();
        })
        .unwrap();
    context.set_interval(id, nanos(10)).unwrap();
    context.start(id, nanos(10)).unwrap();
    context.advance_to(timestamp(113)).unwrap();
    assert_eq!(calls.get(), 1);
    assert_eq!(
        context.timer_remaining(id, timestamp(113)),
        Ok(Some(nanos(4)))
    );
}
