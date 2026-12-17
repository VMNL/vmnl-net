# 0024 Behaviors across systems

- Date: December 8, 2026
- Status: superseded by [0030](0030-behaviors-across-systems.md)

**Context and problem**

Windows, macOS and Linux give different results for some socket calls, like a second shutdown that fails on macOS only.
An identical result for every call costs code that no test can reach.
A difference left to the application can break it on one system only.

**Options considered**

1. Translate the error codes, and document every difference.
2. Give the same result on every system for every call.
3. Give the same result when an application meets the difference in normal use and the difference changes what it does, and document the other differences.

**Option chosen**

[Decision 0030](0030-behaviors-across-systems.md) gives the current choice, which the section Revised on December 12, 2026 below reached.

Option 3.

- A difference changes what the application does when it changes the error to handle, the need for a retry, the use of the processor, or the data the application sees.
- A rare condition of the system, a case that no test can reach, or a difference that the API cannot show stays documented, and the call gives the translated system error.
- The setters keep `VMNL_NET_ENOTCONN` and `VMNL_NET_ENETRESET` on Windows once keep-alive found a dead connection. No test reaches this case, which takes 2 hours by default, and the API cannot read an option back.
- An accept retries after `ECONNABORTED` on POSIX and `WSAECONNRESET` on Windows, as both mean that a waiting connection closed before the accept, and the application can do nothing with them.
- An accept without a free descriptor fails with `EMFILE` on Linux and macOS. Linux keeps the connection waiting, so the listener stays readable and a loop of the application uses the processor, while macOS closes the connection. The criterion asks for one behavior, which waits for its own decision.
- The network errors, like `VMNL_NET_ENETUNREACH`, and the system errors, like `VMNL_NET_ENETDOWN` or `VMNL_NET_ENOBUFS`, stay documented, without fault injection in the tests.

**Reason**

Other libraries make the same split.
The [documentation of Rust](https://doc.rust-lang.org/std/net/struct.TcpStream.html#method.shutdown) states that a second shutdown succeeds on Linux and fails on macOS, without fixing it.
[libuv](https://docs.libuv.org/en/v1.x/tcp.html) translates the error codes and documents many differences, but fixes a few.
On Windows, it sends a connect to 0.0.0.0 to localhost, like Linux.
On Unix, it keeps a spare descriptor to drop a connection after `EMFILE`, in `uv__emfile_trick()` of `src/unix/stream.c`.
Asio and Go retry an accept after `ECONNABORTED`, in `socket_ops.ipp` and `internal/poll/fd_unix.go`.
Asio also maps some Windows errors to portable ones, while Go keeps the Windows codes untranslated.
Option 1 leaves the application to handle differences that it meets in normal use, like `ECONNRESET` after a reset.
Option 2 adds code for cases that no test reaches, like keep-alive finding a dead connection.

**Revised on December 12, 2026**

- The accept no longer retries after `ECONNABORTED` on POSIX and `WSAECONNRESET` on Windows. It gives `VMNL_NET_ECONNABORTED` or `VMNL_NET_ECONNRESET`, which the header of the listener sockets lists.
- An accept without a free descriptor stays documented, as a rare condition of the system. Linux keeps the connection waiting and the listener readable, while macOS closes the connection, as the header of the listener sockets states. A spare descriptor, like the one libuv keeps, would cost one descriptor for each listener.
