// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Exclusive writable reservations and initialized-prefix commit.

use super::Buffer;
use crate::Error;
use crate::VMNLResult;
use std::mem::MaybeUninit;
use vmnl_net_sys as sys;

/// An exclusive, uncommitted reservation in a [`Buffer`].
///
/// Dropping this value commits no bytes. It may leave an enlarged or compacted
/// native allocation, but preserves the buffer's stored contents and length.
///
/// Committing initialization requires an explicit unsafe block:
/// ```compile_fail,E0133
/// use vmnl_net::buffer::Buffer;
/// let mut buffer = Buffer::dynamic(0).unwrap();
/// let prepared = buffer.prepare(4).unwrap();
/// prepared.commit(4).unwrap();
/// ```
#[must_use = "write and commit the reservation, or drop it to leave the stored length unchanged"]
pub struct Prepared<'a> {
    pub(super) buffer: &'a mut Buffer,
    pub(super) views: Vec<sys::VmnlNetBufferView>,
    pub(super) length: usize,
}

impl Prepared<'_> {
    /// Returns the exact number of exposed writable bytes.
    #[must_use]
    #[inline]
    pub fn len(&self) -> usize {
        self.length
    }

    /// Reports whether this reservation exposes no bytes.
    #[must_use]
    #[inline]
    pub fn is_empty(&self) -> bool {
        self.length == 0
    }

    /// Borrows disjoint writable regions in commit order.
    ///
    /// `MaybeUninit` allows writes without permitting reads of uninitialized bytes.
    /// The slices and this iterator cannot outlive the mutable preparation borrow.
    pub fn views_mut(&mut self) -> impl ExactSizeIterator<Item = &mut [MaybeUninit<u8>]> + '_ {
        self.views.iter_mut().map(|view| {
            // SAFETY: preparation holds exclusive access to the live buffer;
            // native views are nonempty, disjoint allocations/regions, bounded
            // below isize::MAX, and MaybeUninit imposes no initialization demand.
            unsafe { std::slice::from_raw_parts_mut(view.data.cast(), view.size) }
        })
    }

    /// Commits the first `initialized_count` bytes across the exposed views.
    ///
    /// Returns `INVALID_ARGUMENT` if the count exceeds this reservation.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] if the count exceeds this reservation.
    /// Any native commit error is preserved without changing its code.
    ///
    /// # Safety
    ///
    /// If the count is within this reservation, the entire prefix of
    /// `initialized_count` bytes, in view order, must have been initialized.
    /// Excessive counts are always rejected without committing any byte.
    /// The caller must not retain any raw pointer that will be
    /// accessed incompatibly with later buffer operations or destruction.
    pub unsafe fn commit(self, initialized_count: usize) -> VMNLResult<()> {
        if initialized_count > self.length {
            return Err(Error::INVALID_ARGUMENT);
        }
        let mut error = 0;
        // SAFETY: the caller establishes initialization; self keeps the buffer
        // exclusive and the count is limited to the exact exposed reservation.
        let is_success = unsafe {
            sys::vmnl_net_buffer_commit(
                self.buffer.pointer.as_ptr(),
                initialized_count,
                &raw mut error,
            )
        };
        Error::check(is_success, error)
    }
}
