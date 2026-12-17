# 0031 System socket

- Date: December 17, 2026
- Status: accepted, supersedes [0017](0017-system-socket.md)

**Context and problem**

TCP and UDP embed a system socket, over BSD sockets and Winsock2.
The three systems differ on blocking calls, on inheritance by child processes, on `SIGPIPE` and on the default of `IPV6_V6ONLY`.
Each kind of socket could forget a setting, or behave differently on each system.
[Decision 0017](0017-system-socket.md) made this choice, then its completion and a revision changed its checks, so this decision gives the current choice in one place.

**Options considered**

1. An internal open that takes a struct of options.
2. An internal open that takes flags.
3. An internal open with fixed settings, and one function per option.

**Option chosen**

Option 3.

- The internal open takes the family and the type. A socket is always non-blocking, not inherited by child processes and never raises `SIGPIPE`.
- Linux opens and accepts with `SOCK_NONBLOCK` and `SOCK_CLOEXEC`, the accept through `accept4()`. macOS lacks them, so it sets `O_NONBLOCK` and `FD_CLOEXEC` after the open, and `FD_CLOEXEC` after the accept, as its `accept()` copies `O_NONBLOCK` from the listening socket.
- On Windows, the open creates the socket with `WSASocketW()` and the flags `WSA_FLAG_OVERLAPPED` and `WSA_FLAG_NO_HANDLE_INHERIT`, so the socket is never inheritable, even for an instant. An accepted socket still goes through `SetHandleInformation()`.
- The family is explicit. A socket is created as IPv4 or IPv6, and an IPv6 socket clears `IPV6_V6ONLY`, so it also serves IPv4 peers through their mapped address.
- Each option has its own function, like reusing the address, and a buffer size of 0 or above `INT_MAX` fails with `VMNL_NET_EINVAL`.
- The broadcast address 255.255.255.255, a wildcard remote address, port 0 and the local address of an unbound socket get the answer of the system, which the headers of the sockets list, as [decision 0030](0030-behaviors-across-systems.md) explains.

**Reason**

No caller can forget the fixed settings, and a socket behaves the same on the three systems, apart from the window on macOS below.
A struct of options was rejected, as every option set before a bind is a boolean.
The flags were replaced, as clang-tidy reports the family next to them as parameters easily swapped.
A generic setter was rejected too, as it would take the system's constants outside the wrapper and let through options that differ between systems.
Falling back to IPv4 when a host without IPv6 refuses an IPv6 socket, with `EAFNOSUPPORT`, was rejected, as the caller would get another family than the one it asked for.
On Windows, creating the socket with `socket()`, then clearing its inheritance with `SetHandleInformation()`, was rejected.
A child process created in between could inherit the socket, and a listener created this way accepts inheritable sockets.
The doc of `accept()` does not say whether an accepted socket keeps the flag of its listener, though a test showed it does, so the accept clears the inheritance anyway.
On Linux, `accept4()` takes one system call where `accept()` and two `fcntl()` would take three.
The [research log](../watch.md) gives the sources.

**Consequences accepted**

- On macOS, a program that another thread starts just after the open or the accept inherits the socket.
- On a host without IPv6, creating an IPv6 socket fails, and an IPv4 socket refuses an IPv6 address.
- An option that differs between systems stays out of the wrapper.
