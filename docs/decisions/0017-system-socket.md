# 0017 System socket

- Date: November 23, 2026
- Status: superseded by [0031](0031-system-socket.md)

**Context and problem**

TCP, UDP and Local embed a system socket, over BSD sockets and Winsock2.
The three systems differ on blocking calls, on inheritance by child processes, on `SIGPIPE` and on the default of `IPV6_V6ONLY`.
Each kind of socket could forget a setting, or behave differently on each system.

**Options considered**

1. An internal open that takes a struct of options.
2. An internal open that takes flags, chosen first on November 23.
3. An internal open with fixed settings, and one function per option.

**Option chosen**

[Decision 0031](0031-system-socket.md) gives the current choice, which the sections Completed on November 27, 2026 and Revised on December 12, 2026 below reached.

Option 3, since November 25.

- The internal open takes the family and the type. A socket is always non-blocking, not inherited by child processes and never raises `SIGPIPE`. macOS lacks `SOCK_CLOEXEC`, so a program that another thread starts just after the open or the accept inherits the socket.
- On Windows, the open creates the socket with `WSASocketW()` and the flags `WSA_FLAG_OVERLAPPED` and `WSA_FLAG_NO_HANDLE_INHERIT`, so the socket is never inheritable, even for an instant.
- The family is explicit. A socket is created as IPv4 or IPv6, and an IPv6 socket clears `IPV6_V6ONLY`, so it also serves IPv4 peers through their mapped address.
- Each option has its own function, like reusing the address.

**Reason**

No caller can forget the fixed settings, and a socket behaves the same on the three systems, apart from this window on macOS.
A struct of options was rejected, as every option set before a bind is a boolean.
The flags were replaced, as clang-tidy reports the family next to them as parameters easily swapped.
A generic setter was rejected too, as it would take the system's constants outside the wrapper and let through options that differ between systems.
The wrapper's option functions share one inside its header, which only takes options that behave the same on every system.
Falling back to IPv4 when a host without IPv6 refuses an IPv6 socket, with `EAFNOSUPPORT`, was rejected, as the caller would get another family than the one it asked for.
A developer knows the machine their program runs on, and when in doubt, they pick IPv4.
On Windows, creating the socket with `socket()`, then clearing its inheritance with `SetHandleInformation()`, was rejected.
A child process created in between could inherit the socket, and a listener created this way accepts inheritable sockets.
A socket that `accept()` returns still goes through `SetHandleInformation()`, as the doc of `accept()` does not say whether it keeps the flag of its listener, though a test showed it does.
The [research log](../watch.md) gives the sources.

**Consequences accepted**

- On a host without IPv6, creating an IPv6 socket fails, and an IPv4 socket refuses an IPv6 address.
- An option that differs between systems stays out of the wrapper.

**Completed on November 27, 2026**

- A datagram socket refuses to connect to 255.255.255.255 without the broadcast option, with `VMNL_NET_EACCES`. Linux refused it, while macOS and Windows accepted it, and Windows then sent to the broadcast address without the option.
- The system socket keeps the option it was given in a bit flag, so the check costs no system call. An option set on the native handle outside the library is not seen.
- A send to 255.255.255.255 goes through the same check, as an IPv6 socket on Windows sent to the mapped ::ffff:255.255.255.255 without the option, where macOS and Linux refused it.
- A directed broadcast address, like 192.168.1.255, stays with the system, as it depends on the netmask of an interface. Linux refuses it at the connection and at the send.
- A wildcard remote address, like 0.0.0.0, and port 0 fail with `VMNL_NET_EADDRNOTAVAIL` at the connection and at the send. A wildcard connected to the host on Linux and macOS and failed on Windows, a send to it reached the host on Linux only, and port 0 failed on macOS only.
- A buffer size of 0 fails with `VMNL_NET_EINVAL`. macOS refused it, while Linux took its minimum and Windows no buffer.
- An unbound socket gives the wildcard address of its version with port 0, where Windows failed with WSAEINVAL.
- The [research log](../watch.md) gives the sources and the tests.

**Revised on December 12, 2026**

- The system socket no longer checks the broadcast address 255.255.255.255, a wildcard remote address, port 0 or the local address of an unbound socket, as [decision 0024](0024-behaviors-across-systems.md) explains. It keeps no broadcast flag, and these calls get the answer of the system, which the headers of the datagram, stream and listener sockets list.
- A buffer size of 0 still fails with `VMNL_NET_EINVAL`.
- Linux accepts with `accept4()` and `SOCK_NONBLOCK | SOCK_CLOEXEC`, in one system call instead of three. macOS copies `O_NONBLOCK` from the listening socket at `accept()`, as `accept_nocancel()` in `bsd/kern/uipc_syscalls.c` of XNU shows, so only `FD_CLOEXEC` is set after it.
