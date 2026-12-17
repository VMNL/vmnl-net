# 0033 ICMP errors on Windows

- Date: December 17, 2026
- Status: accepted, supersedes [0019](0019-icmp-errors-on-windows.md)

**Context and problem**

A datagram sent to a closed port draws an ICMP port unreachable.
Linux and macOS report it at the next send or receive of a connected socket only, as `ECONNREFUSED`.
Windows reports it on every UDP socket, connected or not, as `WSAECONNRESET`, and also reports an expired time to live as `WSAENETRESET`.
A Windows server then fails its next receive whenever a client disappears.
[Decision 0019](0019-icmp-errors-on-windows.md) made this choice, then its completion and a revision changed where the refusal comes, so this decision gives the current choice in one place.

**Options considered**

1. Ignore `WSAECONNRESET` at each receive, like libuv and ENet.
2. Turn both reports off on every UDP socket, with `SIO_UDP_CONNRESET` and `SIO_UDP_NETRESET`, like Go.
3. Turn the port unreachable off when the socket is created, and on again after a connect, like OpenJDK.
4. Never report a port unreachable on any system, and filter `ECONNREFUSED` on POSIX.

**Option chosen**

Option 3, with the expired time to live of option 2.

- The internal open clears `SIO_UDP_CONNRESET` and `SIO_UDP_NETRESET`, and the connect sets `SIO_UDP_CONNRESET` again. A `WSAECONNRESET` on a datagram socket translates to `VMNL_NET_ECONNREFUSED`.
- The refusal comes where the system gives it, as [decision 0030](0030-behaviors-across-systems.md) explains. On POSIX, the next send or receive of a connected socket gives it, and a send that gives it sends nothing. Windows gives it at the receive only.
- A refusal pending before a connect to another peer fails that connect on macOS, which connects the socket anyway, and stays for a later call on Linux and Windows.
- The other ICMP errors that a connected socket stores on POSIX, like a host administratively prohibited or a parameter problem, come as the system gives them.

**Reason**

POSIX cannot turn the report off, so only this option lets a connected socket learn of a closed port on every system.
A connected client learns at once that the port is closed, instead of waiting for a timeout.
It costs one `WSAIoctl()` at the open, and one at the connect.
Options 1 and 2 would hide the error of a connected socket on Windows only.
Option 4 would lose that early warning everywhere.
Sending the datagram again after a refusal on POSIX, and keeping the refusal for the next receive, was dropped, as it added a flag and a second send for a case that the application handles anyway.
The other ICMP errors also have causes of their own at a send, like a missing route for `EHOSTUNREACH` or a datagram too large for `EMSGSIZE`, so a send cannot tell them apart.
OpenJDK, libuv, ENet, Go and Rust pass them through too.
The sources and the tests are in the [research log](../watch.md).

**Consequences accepted**

- An unconnected datagram socket never learns that a port is closed.
- On POSIX, a send on a connected socket can fail with `VMNL_NET_ECONNREFUSED` and send nothing.
- A forged ICMP message can fail a call of a connected socket, on every system.
- The drop of an expired time to live is not tested, as it needs a router on the path.
