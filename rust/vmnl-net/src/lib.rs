// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Safe Rust access to vmnl-net's buffers, clock, contexts and timers.
//!
//! ```
//! use vmnl_net::buffer::Buffer;
//! let mut buffer = Buffer::dynamic(0)?;
//! buffer.append(b"hello")?;
//! let bytes: Vec<u8> = buffer.data(0)?.flatten().copied().collect();
//! assert_eq!(bytes, b"hello");
//! # Ok::<(), vmnl_net::Error>(())
//! ```
//!
//! Native allocations belong to the C library and are released by its destroy
//! functions. Buffer views borrow their owner; contexts own all of their timers.
//! These owners deliberately implement neither `Send` nor `Sync`.

#![deny(missing_docs)]

pub mod allocator;
pub mod buffer;
mod context;
mod error;
mod time;
mod version;

pub use buffer::{Buffer, BufferKind, Data, Prepared, MAX_CAPACITY};
pub use context::{Context, TimerControl, TimerEvent, TimerId};
pub use error::Error;
pub use time::{duration_to_nanos, Timestamp};
pub use version::{version_string, Version};

/// Result of a fallible network operation, preserving its native error code.
pub type VMNLResult<T> = Result<T, Error>;
