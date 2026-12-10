// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Borrowed initialized byte regions captured from a native buffer.

use super::Buffer;
use std::{iter::FusedIterator, marker::PhantomData};
use vmnl_net_sys as sys;

/// Shared slices of committed bytes, borrowing their buffer for `'a`.
pub struct Data<'a> {
    pub(super) views: std::vec::IntoIter<sys::VmnlNetBufferView>,
    pub(super) _owner: PhantomData<&'a Buffer>,
}

impl<'a> Iterator for Data<'a> {
    type Item = &'a [u8];
    fn next(&mut self) -> Option<Self::Item> {
        self.views.next().map(|view| {
            // SAFETY: all bytes are committed and initialized; the buffer remains
            // shared for 'a. A separate slice is made for each native allocation.
            unsafe { std::slice::from_raw_parts(view.data, view.size) }
        })
    }
    fn size_hint(&self) -> (usize, Option<usize>) {
        self.views.size_hint()
    }
}
impl ExactSizeIterator for Data<'_> {}
impl FusedIterator for Data<'_> {}
