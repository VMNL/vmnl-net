# 0025 Sends and receives with a buffer

- Date: December 12, 2026
- Status: accepted

**Context and problem**

The sockets send and receive views, as [decision 0018](0018-sends-and-receives.md) explains.
To receive into a buffer, the application prepares views, receives into them, then commits the bytes received.
To send from a buffer, it reads the views of the stored bytes, sends them, then consumes the bytes sent.
Each step has a count to get right, and a send of a stream may take only part of the bytes.

**Options considered**

1. Views only, and the application calls the buffer functions around each send and receive.
2. Views, plus a send and a receive that take a buffer, named with a `_buffer` suffix.
3. A send and a receive that take a buffer under the plain names, and the views functions named with a `_views` suffix.

**Option chosen**

Option 3, on the stream and datagram sockets, for version 0.3.

- The views functions take the `_views` suffix, like `vmnl_net_socket_stream_receive_views()`, and keep their behavior.
- A receive takes no byte count. It fills the free space that `vmnl_net_buffer_prepare()` gives, then commits the bytes received, and the application reads them with `vmnl_net_buffer_data()`.
- A stream receive first grows a dynamic or chunked buffer whose size equals its capacity, so that it gives `VMNL_NET_SOCKET_RECEIVE_ALLOCATION` free bytes, 65536. A full flat or ring buffer fails with `VMNL_NET_ENOBUFS`.
- A datagram receive asks for `VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE` free bytes, so that any datagram fits. A flat or ring buffer that lacks them fails with `VMNL_NET_ENOBUFS` before the receive, and the datagram stays waiting. The views functions receive into less space.
- Each socket has a receive limit, the most bytes that a receive lets a buffer store, set with `vmnl_net_socket_stream_set_receive_limit()` or `vmnl_net_socket_datagram_set_receive_limit()`. It is `VMNL_NET_SOCKET_RECEIVE_LIMIT`, 1 MiB, on a new socket. A receive stops at the limit, and fails with `VMNL_NET_ENOBUFS` once the buffer stores it. A datagram socket raises a smaller limit to `VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE`, so that an empty buffer always holds a datagram.
- A send takes no byte count either. It sends the stored bytes from the first one, then consumes the bytes sent.
- Both return the number of bytes, and give the errors of the views functions. A receive of a stream also gives 0 bytes with `VMNL_NET_SUCCESS` at the end of the stream.
- The system also gives `VMNL_NET_ENOBUFS` when it lacks memory on POSIX, so the documentation tells a full buffer apart with `vmnl_net_buffer_size()`, `vmnl_net_buffer_capacity()` and the receive limit.
- A stream send takes a fixed number of views from a chunked buffer, one per chunk, and sends the rest at the next call, like any partial send.
- A datagram send sends all the stored bytes as one datagram. A datagram spans at most 5 chunks of 16384 bytes, so a fixed number of views holds any datagram.
- A datagram receive returns the size of the datagram, so the application knows where each datagram ends in the buffer. A datagram larger than the free space, like an IPv6 datagram of more than `VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE` bytes, fails with `VMNL_NET_EMSGSIZE`, and the datagram is lost.

**Reason**

The application writes one call where it wrote three, and keeps no count.
The buffer is the usual way to send and receive, so it gets the plain names.
The views stay for bytes outside a buffer, like a literal, or a header and a payload from two buffers in one send.
Boost.Asio offers both too. Its [DynamicBuffer](https://www.boost.org/doc/libs/release/doc/html/boost_asio/reference/DynamicBuffer_v1.html) has the same prepare, commit, data and consume operations, and [`read()`](https://www.boost.org/doc/libs/release/doc/html/boost_asio/reference/read.html) takes either a sequence of buffers or a dynamic buffer.
Its `read()` into a dynamic buffer takes no byte count either, and sizes each read from the free space, with at least 512 bytes.
The growth of 65536 bytes is the size that libuv suggests to its [allocation callback](https://docs.libuv.org/en/v1.x/handle.html#c.uv_alloc_cb), and the largest read of the [adaptive allocator](https://netty.io/4.1/api/io/netty/channel/AdaptiveRecvByteBufAllocator.html) of Netty.
The receive limit answers [issue #40](https://github.com/VMNL/vmnl-net/issues/40): without it, a peer that sends without end makes a dynamic or chunked buffer grow until the host runs out of memory.
Its default of 1 MiB is the default of [`client_max_body_size`](https://nginx.org/en/docs/http/ngx_http_core_module.html#client_max_body_size) in nginx.
The limit sits on the socket, which receives from the peer, so the buffer functions stay the same and the views functions keep no state.
Option 1 left each application to repeat the same steps, and writing the echo example showed how easily the counts go wrong.
Option 2 gave the longer name to the usual case.

**Consequences accepted**

- Each socket family has a buffer function and a views function for each send and receive.
- The sockets were never released, so the renaming breaks no application.
- `VMNL_NET_ENOMEM` means that a dynamic or chunked buffer could not grow, or that the system lacks memory, which both call for less memory.
- A receive may grow a dynamic or chunked buffer before it knows whether bytes are waiting.
- A datagram send of a buffer that holds several messages sends them all as one datagram.
- A datagram receive needs 65507 free bytes even for a small datagram, so a small flat or ring buffer goes through the views functions.
- A stream receive into a buffer with a few free bytes receives only those bytes, as it keeps no minimum like the 512 bytes of Asio, which would make a small flat or ring buffer fail.
- The limit counts the stored bytes, so the capacity of a dynamic or chunked buffer may pass it by one growth.
