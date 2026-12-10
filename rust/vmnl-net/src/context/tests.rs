// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Internal timer generation and dispatch-guard regression tests.

#![allow(
    clippy::unwrap_used,
    reason = "test assertions deliberately fail on unexpected results; panic cases exercise FFI containment"
)]

use super::*;

#[test]
fn exhausted_slot_generations_are_never_reused() {
    let mut context = Context::new().unwrap();
    let first = context.create_timer(|_, _| {}).unwrap();
    context.remove(first).unwrap();
    context.registry.borrow_mut().slots[first.slot].generation = u64::MAX - 1;
    let last = context.create_timer(|_, _| {}).unwrap();
    assert_eq!(last.slot, first.slot);
    assert_eq!(last.generation, u64::MAX - 1);
    context.remove(last).unwrap();
    let next = context.create_timer(|_, _| {}).unwrap();
    assert_ne!(next.slot, first.slot);
    assert_eq!(context.stop(first), Err(Error::INVALID_ARGUMENT));
    assert_eq!(context.stop(last), Err(Error::INVALID_ARGUMENT));
}

#[test]
fn defensive_reentrance_check_returns_before_native_dispatch() {
    let mut context = Context::new().unwrap();
    context.registry.borrow_mut().is_advancing = true;
    assert_eq!(
        context.advance_to(Timestamp::from_nanos(0)),
        Err(Error::INVALID_ARGUMENT)
    );
    context.registry.borrow_mut().is_advancing = false;
    context.advance_to(Timestamp::from_nanos(0)).unwrap();
}
