# 0026 Contiguous bytes and search

- Date: December 12, 2026
- Status: accepted

**Context and problem**

A parser reads a header, like a length prefix, from the first stored bytes, and looks for a delimiter, like `\r\n`, in the stored bytes.
A ring buffer splits its bytes at the end of its block, and a chunked buffer at the end of each chunk.
A header or a delimiter can then span two views, as [issue #34](https://github.com/VMNL/vmnl-net/issues/34) describes.

**Options considered**

For the first bytes:

1. A copy of the first bytes into memory of the application, which leaves the buffer as it is.
2. A rearrangement of the buffer in place, which then gives one view on the first bytes.

For the search:

1. A search from the first stored byte.
2. A search from an offset, with the parameters of `std::string::find(s, pos, count)`.

**Option chosen**

Option 2 for the first bytes, and option 2 for the search.

- `vmnl_net_buffer_make_contiguous(buffer, nbytes, view, error)` gives one view on exactly the first `nbytes` stored bytes, on every type.
  - A flat or dynamic buffer already keeps its stored bytes in one block.
  - A ring buffer rotates its block in place, so that its first stored byte goes to the start of the block.
  - A chunked buffer moves its stored bytes to the front of its chunks. It fails with `VMNL_NET_ENOBUFS` when `nbytes` is more than a chunk holds.
  - It fails with `VMNL_NET_EINVAL` when `nbytes` is 0, more than the stored bytes, or more than a view holds, as a view is never empty.
- `vmnl_net_buffer_find(buffer, bytes, offset, nbytes, position)` takes the sequence, the offset and the length in the order of `std::string::find()`.
  - It returns `true` and writes the position of the first match from `offset`.
  - It finds an empty sequence at `offset` when `offset` is at most the stored bytes, like `std::string::find()`.
  - It returns `false` and leaves `position` unchanged otherwise, as the library uses no maximum value as a sentinel.
  - `bytes` is a `const void *`, like for `memchr()` and `memcmp()`, so a string literal needs no cast.

**Reason**

The view lets a parser read a header in place after one call, without a copy.
Its size is exactly `nbytes`, so it is the same on every type.
A chunked buffer keeps chunks of one size, which its prepare, resize and shrink rely on.
It cannot make more bytes contiguous than a chunk holds without breaking them.
The offset lets a parser resume a search after the bytes it already searched, at each receive, instead of searching them again.

**Consequences accepted**

- A ring buffer swaps its bytes in O(n) of its capacity, and leaves no copy of them, so it still suits a secret.
- A chunked buffer copies its bytes in O(n) of the stored bytes, and leaves a copy of the last ones in its free space.
- The first search looks for the first byte with `memchr()`, then compares the rest through the views. On a chunked buffer, each comparison walks the chunks before the match, as `vmnl_net_buffer_data()` does.
