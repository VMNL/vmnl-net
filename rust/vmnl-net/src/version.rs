// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Version of the linked native library.

use std::ffi::CStr;
use vmnl_net_sys as sys;

/// Three eight-bit version components, packed like `vmnl_net_version()`.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Version(u32);

impl Version {
    /// Creates a version from its three components.
    #[must_use]
    #[inline]
    pub const fn new(major: u8, minor: u8, patch: u8) -> Self {
        Self((major as u32) << 16 | (minor as u32) << 8 | patch as u32)
    }

    /// Gets the version of the library linked at runtime.
    #[must_use]
    #[inline]
    pub fn current() -> Self {
        // SAFETY: no preconditions or allocation.
        Self(unsafe { sys::vmnl_net_version() })
    }

    /// Returns the major component.
    #[must_use]
    #[inline]
    pub const fn major(self) -> u8 {
        self.0.to_be_bytes()[1]
    }

    /// Returns the minor component.
    #[must_use]
    #[inline]
    pub const fn minor(self) -> u8 {
        self.0.to_be_bytes()[2]
    }

    /// Returns the patch component.
    #[must_use]
    #[inline]
    pub const fn patch(self) -> u8 {
        self.0.to_be_bytes()[3]
    }

    /// Returns the packed native representation.
    #[must_use]
    #[inline]
    pub const fn packed(self) -> u32 {
        self.0
    }
}

impl std::fmt::Display for Version {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "{}.{}.{}", self.major(), self.minor(), self.patch())
    }
}

/// Returns the native static version string, without transferring ownership.
#[must_use]
pub fn version_string() -> &'static CStr {
    // SAFETY: C guarantees a non-null immutable static C string.
    unsafe { CStr::from_ptr(sys::vmnl_net_version_string()) }
}
