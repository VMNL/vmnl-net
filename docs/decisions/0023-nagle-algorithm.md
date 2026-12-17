# 0023 Nagle's algorithm

- Date: December 3, 2026
- Status: accepted, revised on December 12, 2026

**Context and problem**

Nagle's algorithm holds a small TCP write while sent data is unacknowledged.
A small message, like a game input, can then wait for the acknowledgment of the previous one.

**Options considered**

1. The default of the systems, with Nagle's algorithm, like Node.js and libuv.
2. TCP_NODELAY on every TCP socket at its creation and at its accept, like Go.

**Option chosen**

The section Revised on December 12, 2026 below changes some of these points.

Option 2.

- `vmnl_net_socket_stream_create()` and `vmnl_net_socket_listener_accept()` give TCP sockets without Nagle's algorithm, and `vmnl_net_socket_stream_set_no_delay()` brings it back.
- The creation and the accept ignore a failure of the option, as macOS refused it once the peer reset the connection. The next receive then gives `VMNL_NET_ECONNRESET`, like on Linux.

**Reason**

A benchmark that sent 32 KiB on loopback, then received them in reads of 512 bytes, took 19.1 ms per batch on Linux with the algorithm, and 15.6 µs without it.
Without it, each send leaves at once, and a send of 64 bytes took about 1.3 µs on Linux in the same benchmark.
A send of several views still goes in one call.
Option 2 costs one more system call at the creation and at the accept.
On macOS, TCP_NODELAY on an accepted connection that the peer had already reset failed with `EINVAL`, while Linux accepted it, and the next receive gave `ECONNRESET` on both.

**Revised on December 12, 2026**

- macOS no longer refuses the option on an accepted connection that the peer reset, as its stream sockets set `SONPX_SETOPTSHUT` of `SO_NP_EXTENSIONS`, which the sockets they accept inherit, as [decision 0029](0029-connection-of-stream-sockets.md) explains. The accept still ignores a failure of the option.
