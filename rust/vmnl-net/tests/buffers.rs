// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Buffer behavior through the safe API and real native library.
#![allow(
    clippy::unwrap_used,
    reason = "test assertions deliberately fail on unexpected results; panic cases exercise FFI containment"
)]

use vmnl_net::{
    buffer::{Buffer, BufferKind, MAX_CAPACITY},
    Error,
};

fn bytes(buffer: &Buffer) -> Vec<u8> {
    buffer.data(0).unwrap().flatten().copied().collect()
}

#[test]
fn every_kind_preserves_data_and_checks_bounds() {
    for kind in [
        BufferKind::Flat,
        BufferKind::Ring,
        BufferKind::Dynamic,
        BufferKind::Chunked,
    ] {
        let mut buffer = Buffer::new(kind, 32).unwrap();
        assert!(buffer.is_empty());
        assert_eq!(buffer.kind(), kind);
        assert_eq!(buffer.len(), 0);
        assert_eq!(buffer.data(0).unwrap().len(), 0);
        buffer.append(b"hello world").unwrap();
        assert_eq!(bytes(&buffer), b"hello world");
        assert_eq!(
            buffer
                .data(6)
                .unwrap()
                .flatten()
                .copied()
                .collect::<Vec<_>>(),
            b"world"
        );
        assert_eq!(buffer.data(usize::MAX).unwrap().count(), 0);
        assert_eq!(buffer.consume(12), Err(Error::INVALID_ARGUMENT));
        buffer.consume(6).unwrap();
        assert_eq!(bytes(&buffer), b"world");
        let capacity = buffer.capacity();
        buffer.clear();
        assert!(buffer.is_empty());
        assert_eq!(buffer.capacity(), capacity);
    }
}

#[test]
fn empty_preparations_abandonment_and_partial_commits() {
    for kind in [
        BufferKind::Flat,
        BufferKind::Ring,
        BufferKind::Dynamic,
        BufferKind::Chunked,
    ] {
        let mut buffer = Buffer::new(kind, 16).unwrap();
        buffer.append(b"abc").unwrap();
        {
            let mut prepared = buffer.prepare(0).unwrap();
            assert!(prepared.is_empty());
            assert_eq!(prepared.views_mut().count(), 0);
            // SAFETY: an empty prefix is initialized.
            unsafe { prepared.commit(0).unwrap() };
        }
        {
            let mut prepared = buffer.prepare(8).unwrap();
            assert_eq!(prepared.len(), 8);
            for view in prepared.views_mut() {
                for byte in view {
                    byte.write(b'x');
                }
            }
            // Intentionally abandoned, with no implicit commit.
        }
        assert_eq!(bytes(&buffer), b"abc");
        let mut prepared = buffer.prepare(8).unwrap();
        let mut initialized = 0;
        for view in prepared.views_mut() {
            for byte in view {
                if initialized < 5 {
                    byte.write(b'0' + initialized);
                    initialized += 1;
                }
            }
        }
        // SAFETY: only the first five bytes were initialized above.
        unsafe { prepared.commit(5).unwrap() };
        assert_eq!(bytes(&buffer), b"abc01234");
        let prepared = buffer.prepare(2).unwrap();
        // SAFETY: count exceeds the exposed region, so validation rejects it
        // without reading or committing any uninitialized byte.
        assert_eq!(unsafe { prepared.commit(3) }, Err(Error::INVALID_ARGUMENT));
        assert_eq!(buffer.len(), 8);
    }
}

#[test]
fn ring_wraps_read_and_prepared_views_without_copying() {
    let mut buffer = Buffer::ring(8).unwrap();
    buffer.append(b"abcdef").unwrap();
    buffer.consume(4).unwrap();
    let mut prepared = buffer.prepare(5).unwrap();
    let mut source = b"12345".iter();
    assert_eq!(prepared.views_mut().len(), 2);
    for view in prepared.views_mut() {
        for byte in view {
            byte.write(*source.next().unwrap());
        }
    }
    // SAFETY: all five bytes were written in view order.
    unsafe { prepared.commit(5).unwrap() };
    let slices: Vec<_> = buffer.data(0).unwrap().collect();
    assert_eq!(slices, [b"ef12".as_slice(), b"345".as_slice()]);
    buffer.resize(16).unwrap();
    assert_eq!(bytes(&buffer), b"ef12345");
    assert_eq!(buffer.data(0).unwrap().len(), 1);
    buffer.shrink(7).unwrap();
    assert_eq!(bytes(&buffer), b"ef12345");
}

#[test]
fn chunked_crosses_many_native_allocations_and_partial_first_chunk() {
    let mut buffer = Buffer::chunked(0).unwrap();
    let source: Vec<_> = (0..300_001)
        .map(|i| u8::try_from(i % 251).unwrap())
        .collect();
    buffer.append(&source).unwrap();
    assert!(buffer.data(0).unwrap().len() > 10);
    assert_eq!(bytes(&buffer), source);
    buffer.consume(12345).unwrap();
    buffer.append(b"tail").unwrap();
    let mut expected = source[12345..].to_vec();
    expected.extend_from_slice(b"tail");
    assert_eq!(bytes(&buffer), expected);
    assert_eq!(
        buffer
            .data(20_000)
            .unwrap()
            .flatten()
            .copied()
            .collect::<Vec<_>>(),
        expected[20_000..]
    );
    buffer.shrink(buffer.len()).unwrap();
    assert_eq!(bytes(&buffer), expected);
    buffer.consume(buffer.len()).unwrap();
    buffer.shrink(0).unwrap();
    assert_eq!(buffer.capacity(), 0);
    buffer.append(b"again").unwrap();
    assert_eq!(bytes(&buffer), b"again");
}

#[test]
fn capacities_and_native_errors() {
    assert!(matches!(Buffer::flat(0), Err(Error::INVALID_ARGUMENT)));
    assert!(matches!(Buffer::ring(0), Err(Error::INVALID_ARGUMENT)));
    assert!(matches!(
        Buffer::dynamic(MAX_CAPACITY + 1),
        Err(Error::NO_MEMORY)
    ));
    assert!(matches!(Buffer::chunked(usize::MAX), Err(Error::NO_MEMORY)));
    let mut buffer = Buffer::flat(4).unwrap();
    buffer.append(b"1234").unwrap();
    assert_eq!(buffer.append(b"x"), Err(Error::NO_BUFFER_SPACE));
    assert_eq!(buffer.resize(8), Err(Error::NOT_SUPPORTED));
    assert_eq!(buffer.shrink(4), Err(Error::NOT_SUPPORTED));
    let mut buffer = Buffer::dynamic(0).unwrap();
    assert!(buffer.prepare(usize::MAX).is_err());
    buffer.append(b"1234").unwrap();
    assert_eq!(buffer.shrink(3), Err(Error::INVALID_ARGUMENT));
    buffer.resize(1000).unwrap();
    buffer.consume(4).unwrap();
    buffer.shrink(0).unwrap();
    assert_eq!(buffer.capacity(), 0);
    let mut ring = Buffer::ring(1).unwrap();
    assert_eq!(ring.shrink(0), Err(Error::INVALID_ARGUMENT));
}

#[test]
fn deterministic_operation_sequences_match_a_byte_queue() {
    for kind in [
        BufferKind::Flat,
        BufferKind::Ring,
        BufferKind::Dynamic,
        BufferKind::Chunked,
    ] {
        let mut buffer = Buffer::new(kind, 64).unwrap();
        let mut expected = Vec::new();
        let mut seed = 7_u64;
        for _ in 0..2000 {
            seed = seed.wrapping_mul(6_364_136_223_846_793_005).wrapping_add(1);
            let count = ((seed >> 32) % 20) as usize;
            match seed % 4 {
                0 | 1 => {
                    let next = vec![seed.to_le_bytes()[0]; count];
                    match buffer.append(&next) {
                        Ok(()) => expected.extend(next),
                        Err(error) => assert_eq!(error, Error::NO_BUFFER_SPACE),
                    }
                }
                2 => {
                    let count = count.min(expected.len());
                    buffer.consume(count).unwrap();
                    expected.drain(..count);
                }
                _ => {
                    buffer.clear();
                    expected.clear();
                }
            }
            assert_eq!(buffer.len(), expected.len());
            assert_eq!(bytes(&buffer), expected);
        }
    }
}
