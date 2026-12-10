// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Monotonic timestamps and checked nanosecond conversions.

use crate::Error;
use crate::VMNLResult;
use std::time::Duration;
use vmnl_net_sys as sys;

/// Nanoseconds from the native monotonic clock's unspecified origin.
///
/// This is distinct from a duration and from wall-clock time. Explicit values
/// allow deterministic contexts driven by a simulated clock.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Timestamp(u64);

impl Timestamp {
    /// Reads the native clock, including suspend time on supported platforms.
    #[must_use]
    #[inline]
    pub fn now() -> Self {
        // SAFETY: the clock is thread-safe and has no caller-side preconditions.
        Self(unsafe { sys::vmnl_net_clock_now() })
    }

    /// Creates a timestamp in the native or a simulated clock's time domain.
    #[must_use]
    #[inline]
    pub const fn from_nanos(nanoseconds: u64) -> Self {
        Self(nanoseconds)
    }

    /// Returns the native nanosecond representation.
    #[must_use]
    #[inline]
    pub const fn as_nanos(self) -> u64 {
        self.0
    }

    /// Reads the elapsed duration, saturating to zero for a future timestamp.
    #[must_use]
    #[inline]
    pub fn elapsed(self) -> Duration {
        // SAFETY: all u64 start values are accepted by C.
        Duration::from_nanos(unsafe { sys::vmnl_net_clock_elapsed(self.0) })
    }

    /// Subtracts a timestamp, saturating to zero when `earlier` is in the future.
    #[must_use]
    #[inline]
    pub const fn duration_since(self, earlier: Self) -> Duration {
        Duration::from_nanos(self.0.saturating_sub(earlier.0))
    }

    /// Adds a duration, returning `None` if either conversion or addition overflows.
    #[inline]
    pub fn checked_add(self, duration: Duration) -> Option<Self> {
        self.0
            .checked_add(duration_to_nanos(duration).ok()?)
            .map(Self)
    }
}

/// Converts a duration to native nanoseconds without truncation.
///
/// # Errors
/// Returns [`Error::INVALID_ARGUMENT`] if it cannot fit in a `u64`.
pub fn duration_to_nanos(duration: Duration) -> VMNLResult<u64> {
    u64::try_from(duration.as_nanos()).map_err(|_| Error::INVALID_ARGUMENT)
}
