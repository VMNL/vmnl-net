# 0029 Connection of stream sockets

- Date: December 17, 2026
- Status: accepted, supersedes [0022](0022-stream-sockets.md)

**Context and problem**

A TCP client connects without blocking, so the result of its connection comes later.
The systems also give different results for a few calls around the connection, like a send on a socket never connected.
[Decision 0022](0022-stream-sockets.md) first chose option 4, then two revisions moved it to option 2, so this decision gives the current choice in one place.

**Options considered**

1. A function that reads the pending error of the socket, called once the socket is writable and before any send or receive.
2. A wait that reads the result itself while a connection is in progress, with a flag in the system socket.
3. A second connect that ends the connection, with a flag to give one answer on every system.
4. A connection state in the system socket, which the next send, receive, shutdown or read of the pending error completes, and which gives `VMNL_NET_EAGAIN` until then, like `uv_try_write()` in libuv.
5. Option 2, where the wait and the shutdown also ask the system whether a socket not seen connected is, through `getpeername()` on POSIX and `SO_CONNECT_TIME` on Windows.

**Option chosen**

Option 2.

- `vmnl_net_socket_stream_wait_for()` with `VMNL_NET_SOCKET_STREAM_CONNECTED` completes the connection and gives its result. A send or a receive fails with `VMNL_NET_EAGAIN` while the connection is in progress, as the library turns the `ENOTCONN` that a system gives then into it, at a send on macOS and at both calls on Windows, while Linux gives `EAGAIN` itself.
- The wait reads the pending error of the socket, then the address of the peer, and marks the socket connected.
- The wait gives `VMNL_NET_EAGAIN` when the timeout of the application expires, and `VMNL_NET_ETIMEDOUT` only when the system gives up.
- The error of a failed connection comes once on POSIX, then `VMNL_NET_ENOTCONN`, and at each call on Windows.
- A reset of the peer between the end of the connection and the wait gives `VMNL_NET_ECONNRESET` on POSIX, as it consumes the pending error, while Windows gives `VMNL_NET_SOCKET_STREAM_CONNECTED`, then the reset at the next call.
- The wait for the connection fails with `VMNL_NET_ENOTCONN` without a system call on a socket that never started one, as macOS and Windows would wait for the whole timeout.
- A shutdown fails with `VMNL_NET_ENOTCONN` without a system call on a socket neither accepted nor seen connected, by the connect or the wait. Linux abandoned a connection in progress at the shutdown, macOS gave `ENOTCONN` at the next wait, and Windows refused the shutdown.
- A shutdown succeeds when the connection is already gone or shut down, with `ENOTCONN`, `ECONNRESET` or `ECONNABORTED`.
- A connect on a socket seen connected fails with `VMNL_NET_EISCONN` without a system call on POSIX, and a connect on a connecting socket gets `EALREADY` from the system.
- A setter succeeds after a reset, or once both directions are shut down, like on Linux and Windows, as every TCP socket of the system, listeners included, sets `SONPX_SETOPTSHUT` of `SO_NP_EXTENSIONS` on macOS, and the accepted sockets inherit it.
- The other answers, like a connect after a failed connection, a call after a reset, or a send on a socket never connected, come from the system, and the header of the stream sockets lists them.

**Reason**

Option 2 gives the result of the connection at one call, which the application makes before its first send, and needs no extra function.
Option 4 gave one result on every system for every call around the connection, while [decision 0030](0030-behaviors-across-systems.md) keeps it for the cases that an application meets in normal use.
Option 1 left the systems apart, as the [research log](../watch.md#stream-sockets-on-linux-macos-and-windows) shows.
Windows keeps the error of a failed connection after it is read, while Linux and macOS clear it.
Option 3 depends on a second `connect()` that each system answers differently.
Option 5 would let an application that polls the handle itself skip the wait for the connection.
The wait on several sockets of 0.6.0 covers this case instead, as it sees the connection complete and marks the socket.
The loop of libuv learns the result of a connection the same way, as the [research log](../watch.md#connection-state-in-libuv-and-on-windows) shows.
A pending error of 0 does not prove that the connection completed, as POSIX clears the error of a failed connection once a call gave it.
The wait therefore also reads the address of the peer, which then fails, as a test shows.
The checks without a system call cover the cases where a loop of the application waits or connects again, which behaved differently on each system, as the [research log](../watch.md#stream-connections-around-a-failure-on-linux-macos-and-windows) shows.

**Consequences accepted**

- An application waits for `VMNL_NET_SOCKET_STREAM_CONNECTED` after a connect, before its first send or after sends that gave `VMNL_NET_EAGAIN`, as the library only marks the socket connected there, which a shutdown needs.
- The error of a failed connection comes once on POSIX and at each call on Windows.
- Until the wait on several sockets of 0.6.0, an application that polls the handle itself still waits for `VMNL_NET_SOCKET_STREAM_CONNECTED` after a connect.
- A connect after a failed connection differs on each system, and its error changes with the version of macOS, so the tests check only that it fails, as [decision 0027](0027-tests-of-answers-that-change.md) explains.
