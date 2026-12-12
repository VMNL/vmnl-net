# 0022 Stream sockets

- Date: December 3, 2026
- Status: accepted

**Context and problem**

A TCP client connects without blocking, so the result of its connection comes later.
The systems also give different results for a few calls around the connection, like a send on a socket never connected.

**Options considered**

1. A function that reads the pending error of the socket, called once the socket is writable and before any send or receive.
2. A wait that reads the result itself while a connection is in progress, with a flag in the system socket.
3. A second connect that ends the connection, with a flag to give one answer on every system.
4. A connection state in the system socket, which the next send, receive, shutdown or read of the pending error completes, and which gives `VMNL_NET_EAGAIN` until then, like `uv_try_write()` in libuv.

**Option chosen**

Option 4.

- After `VMNL_NET_EINPROGRESS`, a send, a receive, a shutdown or `vmnl_net_socket_stream_pending_error()` fails with `VMNL_NET_EAGAIN` until the connection completes. The socket then becomes writable.
- The first of these calls after it completes the connection. It reads the pending error, then the address of the peer, like Go.
- After a failed connection, the first call gives its error, like `VMNL_NET_ECONNREFUSED`, and the next ones `VMNL_NET_ENOTCONN`.
- Once connected, `vmnl_net_socket_stream_pending_error()` succeeds without a system call, as a send or a receive gives the errors of the socket.
- A send, a receive, a shutdown or a read of the pending error on a socket never connected fails with `VMNL_NET_ENOTCONN`.
- A shutdown succeeds again on a socket already shut down, or whose peer reset the connection.
- `vmnl_net_socket_stream_peer_address()` gives the address of the peer, as an accept may skip it.

**Reason**

Option 4 gives one result on every system, and needs no call between the connection and the first send. It costs two system calls once per connection, then a test of a flag, which a send already made.
Option 1 left the systems apart. Tests showed that Windows keeps the error of a failed connection after it is read, while Linux and macOS clear it. A send right after a failed connection gave `EPIPE` on macOS, `ECONNREFUSED` on Linux and `WSAENOTCONN` on Windows. A send during the connection gave `ENOTCONN` on macOS.
Option 2 makes the wait read the socket, and option 3 depends on a second `connect()` that each system answers differently.
A pending error of 0 does not prove that the connection completed. Right after `connect()` on loopback, `getpeername()` gave `ENOTCONN` on macOS 500 times out of 500, while Linux had already completed the connection.
A send on a socket never connected gave `EPIPE` on Linux, and a receive gave `WSAEINVAL` on Windows, while the other systems gave `ENOTCONN`. A second shutdown failed on macOS only, and a shutdown after a reset failed on Linux and macOS only.

**Completed on December 7, 2026**

- A connect on a socket connected fails with `VMNL_NET_EISCONN`, and on a socket connecting with `VMNL_NET_EALREADY`, without a system call. Linux accepted a second `connect()` once the connection completed, while macOS and Windows gave `EISCONN`.
- A connect after a failed connection fails with `VMNL_NET_EINVAL`, so a new socket must connect. macOS gave `EINVAL`, Linux `ECONNABORTED`, and Windows started a new connection. Allowing it everywhere would mean replacing the system socket on macOS, which changes the handle the application holds.
- A send after a reset fails with `VMNL_NET_ECONNRESET`, and `VMNL_NET_EPIPE` only follows a shutdown. macOS gave `EPIPE`, where Linux and Windows gave `ECONNRESET`.
- After a reset, each send and receive fails with `VMNL_NET_ECONNRESET`, like Windows, as a later receive gave 0 bytes with success on Linux and macOS, like a stream that ended.
- A shutdown ignores a reset like it ignores `ENOTCONN`, as the [Microsoft documentation](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-shutdown) lists WSAECONNRESET for it, although the tests only saw it succeed.
- A setter succeeds after a reset, or once both directions are shut down, like on Linux and Windows. macOS gave `EINVAL`, so a stream socket sets `SONPX_SETOPTSHUT` of `SO_NP_EXTENSIONS` on macOS, which the sockets it accepts inherit. Only a comment of `<sys/socket.h>` documents it, and the tests confirm it.

**Revised on December 12, 2026**

Option 2 replaces option 4, as [decision 0024](0024-behaviours-across-systems.md) explains. `vmnl_net_socket_stream_pending_error()` no longer exists, and the other calls give the answer of the system, except for the checks below.

- `vmnl_net_socket_stream_wait_for()` with `VMNL_NET_SOCKET_STREAM_CONNECTED` completes the connection and gives its result. A send or a receive fails with `VMNL_NET_EAGAIN` until then.
- The wait gives `VMNL_NET_EAGAIN` when the timeout of the application expires, and `VMNL_NET_ETIMEDOUT` only when the system gives up. Windows gave `ETIMEDOUT` at each call, which trapped a loop that waits again.
- The error of a failed connection comes once on POSIX, then `VMNL_NET_ENOTCONN`, and at each call on Windows.
- A reset of the peer between the end of the connection and the wait gives `VMNL_NET_ECONNRESET` on POSIX, as it consumes `SO_ERROR`, while Windows gives `VMNL_NET_SOCKET_STREAM_CONNECTED`, then the reset at the next call.
- A shutdown fails with `VMNL_NET_ENOTCONN`, without a system call, on a socket neither accepted nor seen connected by the wait. Linux abandoned a connection in progress at the shutdown, macOS gave `ENOTCONN` at the next wait, and Windows already refused the shutdown.
- A shutdown succeeds on `ECONNABORTED` like on `ECONNRESET`, as the docs of Microsoft describe both as a socket no longer usable.
- A connect on a socket seen connected fails with `VMNL_NET_EISCONN` without a system call on POSIX. After a reset, Linux started a new connection with a stale connected flag, and macOS gave the reset then `EINVAL`, while Windows already gave `EISCONN`. A connect on a socket connecting gets `EALREADY` from the system.
- A connect after a failed connection gets the answer of the system. Windows starts a new connection, while Linux and macOS give the error of the failed connection while no call gave it yet, then `EINVAL` on macOS, and `ECONNABORTED` once on Linux before it starts a new connection. It stays documented, as macOS cannot connect again.
- After a reset, a receive gives `VMNL_NET_ECONNRESET` once on POSIX, then 0 bytes with success, like a stream that ended. A send gives it once on Linux, then `VMNL_NET_EPIPE`, and `VMNL_NET_EPIPE` on macOS. Windows gives the reset at each call.
- On a socket never connected, a send gives `VMNL_NET_EPIPE` on Linux and `VMNL_NET_ENOTCONN` on macOS and Windows, and a receive gives `VMNL_NET_ENOTCONN` on POSIX and `VMNL_NET_EINVAL` on Windows.

**Revised on December 13, 2026**

A connect after a failed connection still fails on Linux and macOS, but the error of macOS changes with its version. macOS 26.5.1 gave `EINVAL`, and macOS 26.7.3 gave `EISCONN`, so the tests check only the failure, as [decision 0027](0027-tests-of-answers-that-change.md) explains.
