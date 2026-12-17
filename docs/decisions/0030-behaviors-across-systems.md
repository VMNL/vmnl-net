# 0030 Behaviors across systems

- Date: December 17, 2026
- Status: accepted, supersedes [0024](0024-behaviors-across-systems.md)

**Context and problem**

Windows, macOS and Linux give different results for some socket calls, like a second shutdown that fails on macOS only.
An identical result for every call costs code that no test can reach.
A difference left to the application can break it on one system only.
[Decision 0024](0024-behaviors-across-systems.md) made this choice, then a revision changed the accept, so this decision gives the current choice in one place.

**Options considered**

1. Translate the error codes, and document every difference.
2. Give the same result on every system for every call.
3. Give the same result when an application meets the difference in normal use and the difference changes what it does, and document the other differences.

**Option chosen**

Option 3.

- A difference changes what the application does when it changes the error to handle, the need for a retry, the use of the processor, or the data the application sees.
- A rare condition of the system, a case that no test can reach, or a difference that the API cannot show stays documented, and the call gives the translated system error.
- The setters keep `VMNL_NET_ENOTCONN` and `VMNL_NET_ENETRESET` on Windows once keep-alive found a dead connection. No test reaches this case, which takes 2 hours by default, and the API cannot read an option back.
- An accept of a connection that the peer reset before the accept succeeds on the three systems, and the next receive fails with `VMNL_NET_ECONNRESET`, as a test shows. The header of the listener sockets still lists the `VMNL_NET_ECONNABORTED` of POSIX and the `VMNL_NET_ECONNRESET` of Windows, which the docs of the systems give for a connection closed before the accept, and which no test reaches.
- An accept without a free descriptor stays documented, as a rare condition of the system. Linux keeps the connection waiting and the listener readable, while macOS closes the connection.
- The network errors, like `VMNL_NET_ENETUNREACH`, and the system errors, like `VMNL_NET_ENETDOWN` or `VMNL_NET_ENOBUFS`, stay documented. The fault tests make a system call fail only to reach the code that handles the failure, as [decision 0013](0013-mutation-testing.md) explains.

**Reason**

Other libraries make the same split.
The [documentation of Rust](https://doc.rust-lang.org/std/net/struct.TcpStream.html#method.shutdown) states that a second shutdown succeeds on Linux and fails on macOS, without fixing it.
[libuv](https://docs.libuv.org/en/v1.x/tcp.html) translates the error codes and documents many differences, but fixes a few.
On Windows, it sends a connect to 0.0.0.0 to localhost, like Linux.
On Unix, it keeps a spare descriptor to drop a connection after `EMFILE`, in `uv__emfile_trick()` of `src/unix/stream.c`.
Asio and Go retry an accept after `ECONNABORTED`, in `socket_ops.ipp` and `internal/poll/fd_unix.go`, while this library gives it, as a case that no test reaches.
Asio also maps some Windows errors to portable ones, while Go keeps the Windows codes untranslated.
Option 1 leaves the application to handle differences that it meets in normal use, like `ECONNRESET` after a reset.
Option 2 adds code for cases that no test reaches, like keep-alive finding a dead connection.
A spare descriptor, like the one libuv keeps, would cost one descriptor for each listener.

**Consequences accepted**

- An application handles the differences that the headers list, like the two errors of an accept whose connection closed.
- On Windows, the setters of a connection that keep-alive found dead keep failing.
