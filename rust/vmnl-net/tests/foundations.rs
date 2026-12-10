// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Versions, errors and checked time conversions.
use std::time::Duration;
use vmnl_net::{duration_to_nanos, version_string, Error, Timestamp, Version};

#[test]
fn versions_and_unknown_error_codes_are_preserved() {
    assert_eq!(Version::current(), Version::new(0, 3, 0));
    assert_eq!(Version::new(255, 254, 253).packed(), 0x00ff_fefd);
    assert_eq!(
        (
            Version::new(255, 254, 253).major(),
            Version::new(255, 254, 253).minor(),
            Version::new(255, 254, 253).patch()
        ),
        (255, 254, 253)
    );
    assert_eq!(version_string().to_bytes(), b"0.3.0");
    let error = Error::from_code(u32::MAX);
    assert_eq!(error.code(), u32::MAX);
    assert!(error.to_string().contains("4294967295"));
    assert_eq!(error.message().to_bytes(), b"Unknown error");
    assert!(format!("{error:?}").contains("4294967295"));
    assert_eq!(Error::from(u32::from(error)), error);
}

#[test]
fn durations_are_checked_and_clock_is_monotonic() {
    assert_eq!(
        duration_to_nanos(Duration::from_nanos(u64::MAX)),
        Ok(u64::MAX)
    );
    assert_eq!(
        duration_to_nanos(Duration::from_secs(u64::MAX)),
        Err(Error::INVALID_ARGUMENT)
    );
    let before = Timestamp::now();
    let after = Timestamp::now();
    assert!(after >= before);
    assert_eq!(Timestamp::from_nanos(u64::MAX).elapsed(), Duration::ZERO);
    assert!(before.checked_add(Duration::from_secs(u64::MAX)).is_none());
    assert!(Timestamp::from_nanos(u64::MAX)
        .checked_add(Duration::from_nanos(1))
        .is_none());
    assert_eq!(
        Timestamp::from_nanos(5).duration_since(Timestamp::from_nanos(10)),
        Duration::ZERO
    );
    assert_eq!(
        Timestamp::from_nanos(10).duration_since(Timestamp::from_nanos(5)),
        Duration::from_nanos(5)
    );
}
