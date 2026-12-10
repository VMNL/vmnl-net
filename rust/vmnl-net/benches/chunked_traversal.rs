// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Measures complete chunked traversal including descriptor collection.
use std::{hint::black_box, time::Instant};
use vmnl_net::buffer::Buffer;

#[allow(
    clippy::print_stdout,
    reason = "the benchmark prints its measured traversal times"
)]
fn main() -> Result<(), vmnl_net::Error> {
    for size in [1 << 20, 2 << 20, 4 << 20, 8 << 20, 16 << 20] {
        let mut buffer = Buffer::chunked(0)?;
        buffer.append(&vec![42; size])?;
        let iterations = 1000;
        let start = Instant::now();
        for _ in 0..iterations {
            let mut length = 0;
            for view in buffer.data(0)? {
                length += black_box(view).len();
            }
            assert_eq!(black_box(length), size);
        }
        println!(
            "{size} bytes: {:?} per complete traversal",
            start.elapsed() / iterations
        );
    }
    Ok(())
}
