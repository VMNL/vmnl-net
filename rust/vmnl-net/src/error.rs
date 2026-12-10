// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Error codes returned by the native library and wrapper validation.

use crate::VMNLResult;
use std::{ffi::CStr, fmt};
use vmnl_net_sys as sys;

/// A native error code, including codes unknown to this crate version.
#[derive(Clone, Copy, PartialEq, Eq, Hash)]
pub struct Error(u32);

impl Error {
    /// Invalid arguments, including stale timer IDs and excessive durations.
    pub const INVALID_ARGUMENT: Self = Self(sys::VMNL_NET_EINVAL);
    /// An allocation failed, or a requested capacity exceeds the safe limit.
    pub const NO_MEMORY: Self = Self(sys::VMNL_NET_ENOMEM);
    /// A fixed buffer has insufficient free space.
    pub const NO_BUFFER_SPACE: Self = Self(sys::VMNL_NET_ENOBUFS);
    /// An operation is not supported by this buffer kind.
    pub const NOT_SUPPORTED: Self = Self(sys::VMNL_NET_ENOTSUP);

    /// Preserves an arbitrary code without assuming it is a known enum variant.
    #[must_use]
    #[inline]
    pub const fn from_code(code: u32) -> Self {
        Self(code)
    }

    /// Returns the original numeric code.
    #[must_use]
    #[inline]
    pub const fn code(self) -> u32 {
        self.0
    }

    /// Returns the native static description; unknown codes have a fallback text.
    #[must_use]
    #[inline]
    pub fn message(self) -> &'static CStr {
        // SAFETY: the C function returns a non-null, immutable static C string
        // for every u32, including unknown error codes.
        unsafe { CStr::from_ptr(sys::vmnl_net_error_as_string(self.0)) }
    }

    pub(crate) fn check(is_success: bool, code: u32) -> VMNLResult<()> {
        if is_success {
            Ok(())
        } else {
            Err(Self(code))
        }
    }
}

impl From<u32> for Error {
    fn from(code: u32) -> Self {
        Self(code)
    }
}

impl From<Error> for u32 {
    fn from(error: Error) -> Self {
        error.0
    }
}

impl fmt::Display for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{} (code {})", self.message().to_string_lossy(), self.0)
    }
}

impl fmt::Debug for Error {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_tuple("Error")
            .field(&self.0)
            .field(&self.message())
            .finish()
    }
}

impl std::error::Error for Error {}
