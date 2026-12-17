# 0021 Listener sockets

- Date: December 2, 2026
- Status: accepted, revised on December 12, 2026

**Context and problem**

A TCP server binds a socket, listens, then accepts each connection as a new socket.
The systems differ when a server restarts on a port whose connections wait in TIME_WAIT, and when a socket that was never bound listens.

**Options considered**

1. One stream family that binds, listens, accepts and connects, with the system's behavior.
2. A listener family apart from the streams, whose accept returns a stream socket, with one behavior on every system.

**Option chosen**

The section Revised on December 12, 2026 below changes some of these points.

Option 2.

- A listener always lets a port in TIME_WAIT be bound again, and keeps other sockets off a port it listens on. It sets `SO_REUSEADDR` on POSIX and `SO_EXCLUSIVEADDRUSE` on Windows at its creation, with no setter.
- `vmnl_net_socket_listener_listen()` binds and listens in one call, so no listener listens without the address it was given.
- `vmnl_net_socket_listener_accept()` returns a `VmnlNetSocketStream` of the matching type, that the library allocates before the accept, so a lack of memory keeps the connection in the queue.

**Reason**

Linux binds a port in TIME_WAIT again only when the old and the new socket both have `SO_REUSEADDR`, macOS when the new one has it, and Windows always.
A setter could not make "disabled" refuse the bind on Windows, so the option is always on.
Windows also lets two sockets with `SO_REUSEADDR` share a listening port, which `SO_EXCLUSIVEADDRUSE` forbids while still binding a port in TIME_WAIT again.
POSIX binds a socket that listens without a bind to a port of its choice, while Windows refuses it.
A flag in the system socket was rejected in favor of a listen that takes the address.
Option 1 would give a stream socket functions that only a server calls, like `listen()` and `accept()`.

**Consequences accepted**

- A listener cannot bind without listening, to learn its port before it accepts connections.
- A server cannot opt out of binding a port in TIME_WAIT again.

**Completed on December 7, 2026**

- A wait on a listener refuses `VMNL_NET_SOCKET_WRITABLE` with `VMNL_NET_EINVAL`, as a listener never became writable on Linux, macOS and Windows, so a wait for it without limit never ended.

**Revised on December 12, 2026**

- macOS lets a specific address and the wildcard of the same version listen on one port, in either order, and an IPv6 listener on the wildcard listen on the port of an IPv4 listener on the wildcard. A listener thus keeps other sockets off its port on Linux and Windows, while macOS lets these sockets in, as the tests ending in `_except_on_macos` show.

The sources and the tests are in the [research log](../watch.md).
