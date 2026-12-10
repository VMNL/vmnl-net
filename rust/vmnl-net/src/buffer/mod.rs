// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Owned byte queues with borrowed scatter/gather views.
//!
//! `append` initializes and commits bytes in one operation. For native I/O,
//! [`Prepared`] lends uninitialized space and requires an unsafe commit of the
//! initialized prefix. Dropping a preparation leaves the stored length unchanged.
//!
//! A live read prevents mutation:
//! ```compile_fail,E0502
//! use vmnl_net::buffer::Buffer;
//! let mut buffer = Buffer::dynamic(0).unwrap();
//! buffer.append(b"data").unwrap();
//! let mut data = buffer.data(0).unwrap();
//! buffer.clear();
//! println!("{:?}", data.next());
//! ```
//!
//! A live write reservation prevents another mutation:
//! ```compile_fail,E0499
//! use vmnl_net::buffer::Buffer;
//! let mut buffer = Buffer::dynamic(0).unwrap();
//! let mut prepared = buffer.prepare(4).unwrap();
//! buffer.clear();
//! prepared.views_mut().next();
//! ```

mod data;
mod prepared;

pub use data::Data;
pub use prepared::Prepared;

use crate::Error;
use crate::VMNLResult;
use std::{marker::PhantomData, ptr::NonNull, rc::Rc};
use vmnl_net_sys as sys;

/// Conservative maximum requested capacity, leaving room for native growth,
/// chunk rounding and pointer arithmetic below `isize::MAX`.
pub const MAX_CAPACITY: usize = isize::MAX as usize / 2;

/// Memory layout and growth policy of a buffer.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum BufferKind {
    /// One contiguous region with a fixed capacity; prepares may compact data.
    Flat,
    /// A circular region with an explicitly resizable capacity.
    Ring,
    /// A contiguous region that grows automatically.
    Dynamic,
    /// A queue of native chunks that grows without moving stored bytes.
    Chunked,
}

impl BufferKind {
    const fn as_raw(self) -> sys::VmnlNetBufferType {
        match self {
            Self::Flat => sys::VMNL_NET_BUFFER_FLAT,
            Self::Ring => sys::VMNL_NET_BUFFER_RING,
            Self::Dynamic => sys::VMNL_NET_BUFFER_DYNAMIC,
            Self::Chunked => sys::VMNL_NET_BUFFER_CHUNKED,
        }
    }
}

/// A uniquely owned native byte queue, accessed on one thread.
///
/// All mutations require exclusive access, so read and write views cannot outlive
/// or overlap incompatible operations. Native memory is freed by `Drop`.
///
/// ```compile_fail,E0277
/// use vmnl_net::buffer::Buffer;
/// let buffer = Buffer::dynamic(0).unwrap();
/// std::thread::spawn(move || drop(buffer));
/// ```
/// ```compile_fail,E0277
/// fn require_sync<T: Sync>() {}
/// require_sync::<vmnl_net::buffer::Buffer>();
/// ```
pub struct Buffer {
    pointer: NonNull<sys::VmnlNetBuffer>,
    kind: BufferKind,
    _thread: PhantomData<Rc<()>>,
}

impl Buffer {
    /// Creates a buffer. Zero capacity is accepted by dynamic and chunked buffers.
    ///
    /// Returns native allocation/argument errors, or `NO_MEMORY` for capacities
    /// above [`MAX_CAPACITY`]. Chunked capacities are rounded by the C library.
    ///
    /// # Errors
    /// Returns native allocation or argument errors, or [`Error::NO_MEMORY`] above
    /// [`MAX_CAPACITY`]. Flat and ring buffers require nonzero capacity.
    pub fn new(kind: BufferKind, capacity: usize) -> VMNLResult<Self> {
        check_capacity(capacity)?;
        let mut error = 0;
        // SAFETY: kind is valid and error points to initialized writable storage.
        let pointer =
            unsafe { sys::vmnl_net_buffer_create(kind.as_raw(), capacity, &raw mut error) };
        let pointer = NonNull::new(pointer).ok_or(Error::from_code(error))?;
        Ok(Self {
            pointer,
            kind,
            _thread: PhantomData,
        })
    }

    /// Creates a fixed contiguous buffer; capacity must be nonzero.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for zero capacity, or the allocation
    /// and capacity errors documented by [`Self::new`].
    pub fn flat(capacity: usize) -> VMNLResult<Self> {
        Self::new(BufferKind::Flat, capacity)
    }

    /// Creates a circular buffer; capacity must be nonzero.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] for zero capacity, or the allocation
    /// and capacity errors documented by [`Self::new`].
    pub fn ring(capacity: usize) -> VMNLResult<Self> {
        Self::new(BufferKind::Ring, capacity)
    }

    /// Creates an automatically growing contiguous buffer, optionally empty.
    ///
    /// # Errors
    /// Returns the allocation and capacity errors documented by [`Self::new`].
    pub fn dynamic(capacity: usize) -> VMNLResult<Self> {
        Self::new(BufferKind::Dynamic, capacity)
    }

    /// Creates an automatically growing chunked buffer, optionally empty.
    ///
    /// # Errors
    /// Returns the allocation and capacity errors documented by [`Self::new`].
    pub fn chunked(capacity: usize) -> VMNLResult<Self> {
        Self::new(BufferKind::Chunked, capacity)
    }

    /// Returns this buffer's layout and growth policy.
    #[must_use]
    #[inline]
    pub fn kind(&self) -> BufferKind {
        self.kind
    }

    /// Returns the number of initialized, committed bytes.
    #[must_use]
    #[inline]
    pub fn len(&self) -> usize {
        // SAFETY: self uniquely owns a live C handle.
        unsafe { sys::vmnl_net_buffer_size(self.pointer.as_ptr()) }
    }

    /// Returns the number of bytes allocated by the native buffer.
    #[must_use]
    #[inline]
    pub fn capacity(&self) -> usize {
        // SAFETY: self owns a live C handle.
        unsafe { sys::vmnl_net_buffer_capacity(self.pointer.as_ptr()) }
    }

    /// Reports whether no committed bytes remain.
    #[must_use]
    #[inline]
    pub fn is_empty(&self) -> bool {
        // SAFETY: self owns a live C handle.
        unsafe { sys::vmnl_net_buffer_is_empty(self.pointer.as_ptr()) }
    }

    /// Discards stored bytes without releasing capacity or erasing their memory.
    pub fn clear(&mut self) {
        // SAFETY: the mutable borrow excludes all views and other mutations.
        unsafe { sys::vmnl_net_buffer_clear(self.pointer.as_ptr()) }
    }

    /// Grows capacity to at least `capacity`; smaller requests are no-ops.
    ///
    /// Flat buffers return `NOT_SUPPORTED`. Allocation failure returns `NO_MEMORY`.
    ///
    /// # Errors
    /// Returns [`Error::NOT_SUPPORTED`] for flat buffers, or
    /// [`Error::NO_MEMORY`] if allocation or the capacity check fails.
    pub fn resize(&mut self, capacity: usize) -> VMNLResult<()> {
        check_capacity(capacity)?;
        let mut error = 0;
        // SAFETY: the handle is live and exclusively borrowed; capacity is bounded.
        let is_success =
            unsafe { sys::vmnl_net_buffer_resize(self.pointer.as_ptr(), capacity, &raw mut error) };
        Error::check(is_success, error)
    }

    /// Shrinks capacity while preserving stored bytes.
    ///
    /// A capacity below `len()` is invalid. Flat buffers do not support shrinking;
    /// ring buffers require a nonzero capacity. Chunked buffers retain occupied
    /// chunks and may therefore keep more than the requested capacity.
    ///
    /// # Errors
    /// Returns [`Error::NOT_SUPPORTED`] for flat buffers,
    /// [`Error::INVALID_ARGUMENT`] for a capacity below the stored length or a
    /// zero ring capacity, or [`Error::NO_MEMORY`] on allocation failure.
    pub fn shrink(&mut self, capacity: usize) -> VMNLResult<()> {
        check_capacity(capacity)?;
        let mut error = 0;
        // SAFETY: the handle is live and exclusively borrowed.
        let is_success =
            unsafe { sys::vmnl_net_buffer_shrink(self.pointer.as_ptr(), capacity, &raw mut error) };
        Error::check(is_success, error)
    }

    /// Appends initialized bytes, preparing, copying and committing internally.
    ///
    /// Returns `NO_BUFFER_SPACE` for a full fixed buffer, or allocation errors.
    ///
    /// # Errors
    /// Returns [`Error::NO_BUFFER_SPACE`] for insufficient fixed-buffer space,
    /// or [`Error::NO_MEMORY`] for allocation failure or an excessive resulting length.
    pub fn append(&mut self, bytes: &[u8]) -> VMNLResult<()> {
        let mut prepared = self.prepare(bytes.len())?;
        let mut offset = 0;
        for view in prepared.views_mut() {
            // SAFETY: bytes is a disjoint initialized source; preparation exposes
            // writable, non-overlapping destination regions of exactly bytes.len().
            unsafe {
                std::ptr::copy_nonoverlapping(
                    bytes.as_ptr().add(offset),
                    view.as_mut_ptr().cast(),
                    view.len(),
                );
            };
            offset += view.len();
        }
        // SAFETY: every byte in the exposed prefix was initialized above.
        unsafe { prepared.commit(bytes.len()) }
    }

    /// Reserves exactly `count` exposed bytes for writing, without initializing them.
    ///
    /// The native allocation may be larger. A preparation never commits on drop.
    /// Returns allocation errors or `NO_BUFFER_SPACE` for full flat/ring buffers.
    /// Requests whose resulting stored length exceeds [`MAX_CAPACITY`] are rejected.
    ///
    /// # Errors
    /// Returns [`Error::NO_BUFFER_SPACE`] for insufficient fixed-buffer space,
    /// or [`Error::NO_MEMORY`] if native/descriptor allocation or the length check fails.
    pub fn prepare(&mut self, count: usize) -> VMNLResult<Prepared<'_>> {
        check_capacity(self.len().checked_add(count).ok_or(Error::NO_MEMORY)?)?;
        let mut views = Vec::new();
        grow_views(&mut views, usize::from(count != 0))?;
        loop {
            let mut nviews = views.len();
            let mut error = 0;
            // SAFETY: views is writable for nviews descriptors (its dangling
            // non-null pointer is unused for count=0), and self is exclusive.
            let is_success = unsafe {
                sys::vmnl_net_buffer_prepare(
                    self.pointer.as_ptr(),
                    count,
                    views.as_mut_ptr(),
                    &raw mut nviews,
                    &raw mut error,
                )
            };
            if is_success {
                views.truncate(nviews);
                break;
            }
            if error != sys::VMNL_NET_EINVAL || views.len() >= count {
                return Err(Error::from_code(error));
            }
            // EINVAL here means too few descriptors. All native prepare
            // implementations reject that case before modifying stored bytes.
            let next = views.len().saturating_mul(2).min(count);
            grow_views(&mut views, next)?;
        }
        let mut remaining = count;
        for view in &mut views {
            view.size = view.size.min(remaining);
            remaining -= view.size;
        }
        views.retain(|view| view.size != 0);
        debug_assert_eq!(remaining, 0);
        Ok(Prepared {
            buffer: self,
            views,
            length: count,
        })
    }

    /// Borrows every stored region after `offset`, in order.
    ///
    /// An offset at or beyond `len()` produces an empty iterator. Descriptor
    /// storage can fail with `NO_MEMORY`. No byte payload is copied.
    /// Geometric descriptor growth makes construction O(number of views), even
    /// for chunked buffers; iteration visits each captured view exactly once.
    ///
    /// # Errors
    /// Returns [`Error::NO_MEMORY`] if descriptor storage cannot be allocated.
    pub fn data(&self, offset: usize) -> VMNLResult<Data<'_>> {
        let remaining = self.len().saturating_sub(offset);
        let mut views = Vec::new();
        if remaining != 0 {
            grow_views(&mut views, 1)?;
            loop {
                let mut nviews = views.len();
                // SAFETY: self remains shared and immutable; descriptors are
                // writable and all returned regions contain committed bytes.
                let described = unsafe {
                    sys::vmnl_net_buffer_data(
                        self.pointer.as_ptr(),
                        offset,
                        views.as_mut_ptr(),
                        &raw mut nviews,
                    )
                };
                if described == remaining {
                    views.truncate(nviews);
                    break;
                }
                let next = views.len().saturating_mul(2).min(remaining);
                debug_assert!(next > views.len());
                grow_views(&mut views, next)?;
            }
        }
        Ok(Data {
            views: views.into_iter(),
            _owner: PhantomData,
        })
    }

    /// Discards the first `count` bytes, returning `INVALID_ARGUMENT` above `len()`.
    ///
    /// This operation does not erase consumed bytes.
    ///
    /// # Errors
    /// Returns [`Error::INVALID_ARGUMENT`] if `count` exceeds the stored length.
    pub fn consume(&mut self, count: usize) -> VMNLResult<()> {
        let mut error = 0;
        // SAFETY: the handle is live and exclusive; C validates count.
        let is_success =
            unsafe { sys::vmnl_net_buffer_consume(self.pointer.as_ptr(), count, &raw mut error) };
        Error::check(is_success, error)
    }
}

impl Drop for Buffer {
    fn drop(&mut self) {
        // SAFETY: exactly one owner destroys this handle, after all borrows end.
        unsafe { sys::vmnl_net_buffer_destroy(self.pointer.as_ptr()) }
    }
}

fn check_capacity(capacity: usize) -> VMNLResult<()> {
    if capacity <= MAX_CAPACITY {
        Ok(())
    } else {
        Err(Error::NO_MEMORY)
    }
}

fn grow_views(views: &mut Vec<sys::VmnlNetBufferView>, length: usize) -> VMNLResult<()> {
    views
        .try_reserve(length - views.len())
        .map_err(|_| Error::NO_MEMORY)?;
    views.resize(
        length,
        sys::VmnlNetBufferView {
            data: std::ptr::null_mut(),
            size: 0,
        },
    );
    Ok(())
}
