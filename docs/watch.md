# Watch

This file keeps track of the watch that the decisions of the library are built on.
The [references](references.md) list the readings by milestone.

The watch follows the RFCs, articles on networking and timers, the docs of the systems, and the releases of the candidate dependencies and of libraries with the same goals.

## The intrusive list of Linux

> October 12, 2026

- Status: Adopted in [6aa55e1](https://github.com/VMNL/vmnl-net/commit/6aa55e1)
- Source: The intrusive list of Linux, [include/linux/list.h](https://github.com/torvalds/linux/blob/master/include/linux/list.h)

### Subject

A generic doubly linked list whose links live inside the structures they chain.

- What it changes: One list serves every module that chains structures, without allocating per link
- What I did: Ported it as the library's intrusive list, first for a context's active timers sorted by deadline, now also for the chunked buffer's chunks

## Process alternation and random interleaving

> November 22, 2026

- Status: Tested
- Source: [random interleaving](https://github.com/google/benchmark/blob/v1.9.5/docs/random_interleaving.md) and [paused timing](https://github.com/google/benchmark/blob/v1.9.5/docs/user_guide.md) in the docs of Google Benchmark 1.9.5, and [Rigorous Benchmarking in Reasonable Time](https://doi.org/10.1145/2464157.2464160) by Tomas Kalibera and Richard Jones (ISMM 2013)

### Subject

Google Benchmark can interleave the repetitions of different benchmarks at random, and warns that pausing the timer has a high overhead.
Kalibera and Jones repeat the runs at every level where the results vary, the executions included.

- What it changes: Repetitions in one process miss the variation between processes, so a comparison of two builds needs runs in new processes
- What I did: tools/compare_benchmarks.sh runs each build 9 times in turn, each run in a new process, as [decision 0004](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0004-benchmark-comparison-on-a-reference-machine.md) explains

## Mutation testing with mutmut and Mull

> November 24, 2026

- Status: Adopted in [63392a7](https://github.com/VMNL/vmnl-net/commit/63392a7)
- Source: A [reel by Stanislav Zmiev](https://www.instagram.com/reel/DgGDjy5A2hy/) on mutation testing with mutmut, and the [docs of Mull 0.39.1](https://mull.readthedocs.io/en/latest/)

### Subject

Mutation testing changes the code one small edit at a time and runs the tests on each change.
A change that no test catches shows code that runs without being checked.
mutmut only handles Python, and Mull handles C through a plugin of Clang, on Linux and macOS.

- What it changes: Some mutants survive on one system only, like a check that the system already makes, and others show a missing test
- What I did: Ran Mull 0.39.1 with LLVM 19 on Ubuntu 24.04 in a container and on macOS 26.5.1, merged both reports with jq, added the missing tests, simplified the code that served nothing, left out the boundary mutators, and added a CI job on both systems, as [decision 0013](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0013-mutation-testing.md) explains

## SIO_UDP_CONNRESET in OpenJDK, Go, libuv and ENet

> November 26, 2026

- Status: Tested
- Source: [Winsock IOCTLs](https://learn.microsoft.com/en-us/windows/win32/winsock/winsock-ioctls) in the docs of Microsoft, the Windows code of [OpenJDK](https://github.com/openjdk/jdk/blob/master/src/java.base/windows/native/libnio/ch/Net.c), [libuv](https://github.com/libuv/libuv/blob/v1.x/src/win/udp.c) and [ENet](https://github.com/lsalzman/enet/blob/master/win32.c), and the [Windows code of Go](https://github.com/golang/go/blob/master/src/net/fd_windows.go) with its issues [5834](https://github.com/golang/go/issues/5834) and [68614](https://github.com/golang/go/issues/68614)

### Subject

Windows reports an ICMP port unreachable on every UDP socket, connected or not, as WSAECONNRESET at the next receive.
It reports an expired time to live as WSAENETRESET.
OpenJDK clears SIO_UDP_CONNRESET when it creates a datagram socket, and sets it again after a connect.
Go clears SIO_UDP_CONNRESET and SIO_UDP_NETRESET on every UDP socket and never sets them again.
libuv and ENet set neither, and ignore WSAECONNRESET at each receive.

- What it changes: A client that disappears makes the next receive of a Windows server fail. In a test, an unconnected socket gave EAGAIN on Linux and macOS and WSAECONNRESET on Windows, and a connected socket gave ECONNREFUSED on Linux and macOS and WSAECONNRESET on Windows
- What I did: Followed OpenJDK, and also cleared SIO_UDP_NETRESET like Go, as [decision 0033](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0033-icmp-errors-on-windows.md) explains. A connected socket now reports a port unreachable as VMNL_NET_ECONNREFUSED on every system

## Socket inheritance after accept on Windows

> November 26, 2026

- Status: Tested
- Source: [accept](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-accept), [WSAAccept](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsaaccept) and [WSASocketW](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsasocketw) in the docs of Microsoft, the post [accept() and socket inheritance](https://purplesyringa.moe/blog/accept-and-socket-inheritance/), the Windows code of [CPython](https://github.com/python/cpython/blob/main/Modules/socketmodule.c) and [Rust](https://github.com/rust-lang/rust/blob/master/library/std/src/sys/net/connection/socket/windows.rs), and the review of [libplctag #678](https://github.com/libplctag/libplctag/pull/678)

### Subject

The docs of Microsoft say that a socket from accept() has the same properties as its listener, without naming the inheritance.
The post found that an accepted socket follows the flag its listener got at creation, not one set later with SetHandleInformation(), and that Wine always returns inheritable sockets.
Rust relies on the listener, while CPython and libplctag still clear the flag after accept().

- What it changes: An accepted socket is not inheritable when its listener was created with WSA_FLAG_NO_HANDLE_INHERIT. In a test on Windows 11, the IPv4 and IPv6 sockets accepted by such a listener kept its flag
- What I did: Kept SetHandleInformation() after accept(), as [decision 0031](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0031-system-socket.md) explains, since Microsoft does not document the behavior and Wine differs

## accept() and its flags on Linux and macOS

> December 12, 2026

- Status: Tested
- Source: [accept(2)](https://man7.org/linux/man-pages/man2/accept.2.html) of Linux, the man page accept(2) of macOS, and `accept_nocancel()` in [bsd/kern/uipc_syscalls.c](https://github.com/apple-oss-distributions/xnu/blob/main/bsd/kern/uipc_syscalls.c) of XNU

### Subject

accept(2) of Linux says that, unlike BSD, the new socket does not inherit file status flags such as O_NONBLOCK from the listening socket.
accept4() sets O_NONBLOCK and FD_CLOEXEC with SOCK_NONBLOCK and SOCK_CLOEXEC.
The man page of macOS only says that the new socket has the same properties.
XNU copies the file flags of the listening socket to the new descriptor, O_NONBLOCK included.
A test on macOS showed that the accepted socket keeps O_NONBLOCK and lacks FD_CLOEXEC.

- What it changes: An accept took three system calls on Linux, and on macOS it made a socket non-blocking when it already was
- What I did: Linux accepts with accept4(), and macOS only sets FD_CLOEXEC after accept(), as [decision 0031](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0031-system-socket.md) records

## Broadcasts and connected sends on Linux, macOS and Windows

> November 27, 2026

- Status: Tested
- Source: [connect(2)](https://man7.org/linux/man-pages/man2/connect.2.html) of Linux, the man pages connect(2) and send(2) of macOS, and [connect](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-connect) in the docs of Microsoft

### Subject

The three docs say that connecting a datagram socket to a broadcast address without SO_BROADCAST fails with EACCES.
A test on the three systems showed that only Linux refuses it.
macOS accepts the connection and refuses the send, while Windows accepts both and sends to the broadcast address.
A send to 255.255.255.255 without the option fails with EACCES everywhere, but an IPv6 socket on Windows sends to the mapped ::ffff:255.255.255.255 without it.
On a connected socket, macOS refuses a send to an address with EISCONN, as its send(2) says, while Linux and Windows send to that address.

- What it changes: The same program could broadcast on Windows and fail on Linux, and a send to an address on a connected socket worked on two systems out of three
- What I did: The wrapper refuses 255.255.255.255, mapped or not, without the option, and an address on a connected socket, on every system, as decisions [0017](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0017-system-socket.md) and [0018](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0018-sends-and-receives.md) explain. Linux also refused the directed broadcast address 172.17.255.255 of a Docker network, at the connection and at the send, which the wrapper leaves to the system
- Revised on December 12, 2026: The wrapper no longer refuses 255.255.255.255 without the option, so a connect or a send to it gets the answer of the system, as [decision 0030](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0030-behaviors-across-systems.md) explains. It still refuses an address on a connected socket
- Revised on December 13, 2026: The macOS runners of GitHub refused every broadcast with EHOSTUNREACH, or EPIPE once connected, so the tests check only that the send fails, as [decision 0027](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0027-tests-of-answers-that-change.md) explains

## Stream sockets on Linux, macOS and Windows

> December 2, 2026

- Status: Tested
- Source: tests on Linux, macOS and Windows, and [getsockopt](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-getsockopt) and [WSARecvFrom](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsarecvfrom) in the docs of Microsoft

### Subject

A test connected TCP sockets on loopback without blocking.
A connect to a closed port started with EINPROGRESS, or WSAEWOULDBLOCK on Windows, which then reported the refusal after about 2 seconds.
SO_ERROR gave ECONNREFUSED, and a second read gave it again on Windows only.
A send at that point, without reading SO_ERROR, failed with EPIPE on macOS, ECONNREFUSED on Linux and WSAENOTCONN on Windows.
On a socket never connected, a send failed with EPIPE on Linux and a receive with WSAEINVAL on Windows, while the other systems gave ENOTCONN.
A second shutdown for sending failed with ENOTCONN on macOS only, and a shutdown after a reset from the peer failed with ENOTCONN on Linux and macOS, while Windows succeeded.
Right after connect(), getpeername() gave ENOTCONN on macOS, while Linux had already completed the connection, and a send then failed with ENOTCONN on macOS.

- What it changes: The same program got a different error on each system for these cases, and a failed connection kept its error on Windows only
- What I did: The next send, receive, shutdown or read of the pending error completes the connection, gives EAGAIN until then and the error of a failed connection once, and the wrapper gives one result on every system for the other cases, as [decision 0022](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0022-stream-sockets.md) explains
- Revised on December 12, 2026: The wait for VMNL_NET_SOCKET_STREAM_CONNECTED completes the connection and gives its result. The wrapper only checks the shutdown and the connect of a socket seen connected, and the other cases give the answer of the system, which the header of the stream sockets lists, as [decision 0029](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0029-connection-of-stream-sockets.md) now records

## Stream connections around a failure on Linux, macOS and Windows

> December 12, 2026

- Status: Tested
- Source: tests on Linux, macOS and Windows, and [shutdown](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-shutdown) in the docs of Microsoft

### Subject

A shutdown during a connection abandoned the connection on Linux, made the next wait fail with ENOTCONN on macOS, and failed on Windows.
After a failed connection, a new connect started a new connection on Windows, failed with EINVAL on macOS, and failed once with ECONNABORTED on Linux, which then started a new connection.
A reset of the peer between the end of the connection and the wait made the wait fail with ECONNRESET on POSIX, as it reads SO_ERROR, while Windows reported the connection, then the reset at the next call.
A connect on a socket connected then reset started a new connection on Linux, gave the reset then EINVAL on macOS, and EISCONN on Windows.
A connection that the system gave up on gave ETIMEDOUT at each wait on Windows.

- What it changes: A loop that waits or connects again behaved differently on each system
- What I did: A shutdown fails with ENOTCONN on a socket neither accepted nor seen connected, a connect on a socket seen connected fails with EISCONN on POSIX, a wait for the connection whose timeout expires gives EAGAIN, and the other cases stay documented, as [decision 0029](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0029-connection-of-stream-sockets.md) records
- Revised on December 13, 2026: macOS 26.7.3 gave EISCONN to a new connect after a refused connection, so the tests check only that it fails, as [decision 0027](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0027-tests-of-answers-that-change.md) explains

## Connection state in libuv and on Windows

> December 17, 2026

- Status: Tested
- Source: [stream.c](https://github.com/libuv/libuv/blob/v1.x/src/unix/stream.c), [tcp.c](https://github.com/libuv/libuv/blob/v1.x/src/unix/tcp.c) and [uv-common.h](https://github.com/libuv/libuv/blob/v1.x/src/uv-common.h) of libuv, [SOL_SOCKET socket options](https://learn.microsoft.com/en-us/windows/win32/winsock/sol-socket-socket-options) in the docs of Microsoft, and tests on Linux and Windows 11 26H2

### Subject

libuv keeps flags on its handles, like UV_HANDLE_READABLE, UV_HANDLE_WRITABLE and UV_HANDLE_SHUT.
Its uv_shutdown() fails with UV_ENOTCONN on these flags alone, without a system call, and its loop learns the result of a connection by reading SO_ERROR once the socket is writable.
The docs of Microsoft say that getsockopt() fails with SO_CONNECT_TIME on a socket not connected, while a test on Windows got 0xFFFFFFFF for a socket never connected, connecting or refused, and 0 for a connected or accepted one.
getpeername() answered on a connecting socket on Windows, and failed with ENOTCONN on Linux.
getsockname() failed with WSAEINVAL on Windows before the connect, and answered once the connect started.
A send on a connecting socket failed with EAGAIN on Linux.

- What it changes: An application that polls the handle itself sees a connection complete, which the flags of the library miss until a wait for the connection
- What I did: The flags stay, and the wait on several sockets of 0.6.0 marks the socket connected, as [decision 0029](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0029-connection-of-stream-sockets.md) records

## Listening sockets on Linux, macOS and Windows

> December 2, 2026

- Status: Tested
- Source: tests on Linux, macOS and Windows, and [Using SO_REUSEADDR and SO_EXCLUSIVEADDRUSE](https://learn.microsoft.com/en-us/windows/win32/winsock/using-so-reuseaddr-and-so-exclusiveaddruse) in the docs of Microsoft

### Subject

A test bound a listener again to a port whose server connection waited in TIME_WAIT.
Linux accepted it only when the old and the new socket both had SO_REUSEADDR, macOS when the new one had it, and Windows always, whatever the options.
A second listener on a port already listening failed everywhere, except on Windows when both sockets had SO_REUSEADDR, and SO_EXCLUSIVEADDRUSE refused it while still allowing the TIME_WAIT case.
A listen() on a socket never bound succeeded on Linux and macOS, on a port the system chose, and failed with WSAEINVAL on Windows.

- What it changes: A server could restart at once on Windows and fail for a minute on Linux, and a listener without a bind behaved differently on each system
- What I did: The listener sets the option at its creation and binds inside its listen, as [decision 0021](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0021-listener-sockets.md) explains
- Revised on December 12, 2026: A second listener on a port already listening also succeeds on macOS for a specific address and the wildcard of the same version, and for an IPv6 wildcard on the port of an IPv4 wildcard, as the tests ending in `_except_on_macos` show

## Accept without a free descriptor on Linux and macOS

> December 12, 2026

- Status: Tested
- Source: tests on Linux and macOS, and `uv__emfile_trick()` in `src/unix/stream.c` of libuv

### Subject

An accept without a free descriptor failed with `EMFILE` on Linux and macOS.
Linux kept the connection in the queue, so the listener stayed readable, and a loop that waits then accepts used the processor until a descriptor came free.
macOS closed the connection, and the client received the end of the stream.
Windows has no limit on descriptors per process, so no test reaches the case there.

- What it changes: A server out of descriptors spins on Linux and drops the connection on macOS
- What I did: The accept gives `VMNL_NET_EMFILE`, and the header of the listener sockets states both behaviors, as [decision 0030](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0030-behaviors-across-systems.md) keeps this rare condition of the system documented. A spare descriptor, as libuv keeps, would cost one descriptor for each listener

## Stream connections to the socket itself on Linux, macOS and Windows

> December 12, 2026

- Status: Tested
- Source: tests on Linux, macOS and Windows, and `doDialTCPProto()` in `src/net/tcpsock_posix.go` of Go

### Subject

A test connected TCP sockets to a closed port of 127.0.0.1, with a local port chosen by the system, until one connected.
Linux connected a socket to itself after 25,835 attempts on the even port 50000, and never in 40,000 attempts on the odd port 50001, as it picks even ports for a connection.
Windows picks its ports in turn, so it connected a socket to itself after 14,627 attempts on port 55001, then at the first attempt on port 55002.
macOS never did in 60,000 attempts for each of two ports.
Go detects this case and connects again, twice at most.

- What it changes: A client that retries a connection to a local server not yet started can end up connected to itself, and receive its own bytes
- What I did: The header of the stream sockets states the case and that a listening port outside the range of ports that the system picks avoids it, as [decision 0030](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0030-behaviors-across-systems.md) keeps rare conditions of the system documented

## Answers of macOS 26.7.3 on the runners of GitHub

> December 13, 2026

- Status: Tested
- Source: a probe of raw system calls on the runners `macos-26` and `macos-26-intel`, compared with a local Mac on macOS 26.5.1, and three runs of the tests that failed

### Subject

Seven tests failed on the macOS runners only.
After a refused connection, a new connect gave EISCONN on macOS 26.7.3, whether a call read the error or not, where macOS 26.5.1 gave ECONNREFUSED then EINVAL.
A broadcast to 255.255.255.255 failed with EHOSTUNREACH even with SO_BROADCAST, and a send on a socket connected to it failed with EPIPE, where a local Mac gave EACCES without the option.
A wait for the connection on a socket whose send buffer was full saw room come back in all 3 runs on arm64 over IPv6, and in 3 runs out of 6 on x86-64.
macOS grew the send buffer on its own, from 147 KiB up to 409 KiB on a local Mac, and fixed buffer sizes made room come back in almost every fill.

- What it changes: A test that checks the exact answer of the system fails on a new version or another network, while the library did not change
- What I did: The tests check only the success or the failure of these calls, and the test of the full send buffer is removed, as [decision 0027](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0027-tests-of-answers-that-change.md) explains

## Datagram inputs that the systems treat differently

> November 27, 2026

- Status: Tested
- Source: tests on Linux, macOS and Windows, and [WSARecvFrom](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsarecvfrom) and [getsockname](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-getsockname) in the docs of Microsoft

### Subject

A test sent the same inputs through raw system calls on the three systems.
A wildcard remote address connected on Linux and macOS and failed on Windows, and a send to it reached the host on Linux, failed with EHOSTUNREACH on macOS and with WSAEADDRNOTAVAIL on Windows.
A connect to port 0 failed on macOS only.
A buffer size of 0 failed on macOS only.
More than 1024 views failed on Linux and macOS only.
A receive or getsockname() on an unbound socket failed with WSAEINVAL on Windows only.
No connect failed with the same error on the three systems.
The closest was a link-local address on an unknown interface, with EINVAL on macOS and ENETUNREACH on Linux and Windows.
The largest datagram sent on loopback was 9216 bytes on macOS, its default send buffer, and 65507 bytes over IPv4 and 65527 over IPv6 elsewhere.
macOS also sent 65528 bytes over IPv6 and lost them.
A send buffer of 65527 bytes was the smallest that let macOS reach both limits.

- What it changes: The same program behaved differently on each system for these inputs
- What I did: The wrapper checks them itself and gives one result on every system, as decisions [0017](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0017-system-socket.md) and [0018](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0018-sends-and-receives.md) record
- Revised on December 12, 2026: The wrapper no longer checks the wildcard address, port 0, the local address of an unbound socket or the size of an IPv6 datagram, which get the answer of the system, as [decision 0030](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0030-behaviors-across-systems.md) explains. It still refuses a buffer size of 0 and more than 1024 views, with VMNL_NET_EINVAL, and gives VMNL_NET_EAGAIN for a receive on an unbound socket

## ECONNREFUSED on UDP sockets

> November 27, 2026

- Status: Tested
- Source: [udp(7)](https://man7.org/linux/man-pages/man7/udp.7.html), [send(2)](https://man7.org/linux/man-pages/man2/send.2.html) and [recv(2)](https://man7.org/linux/man-pages/man2/recv.2.html) of Linux, `icmp_err_convert[]` in [net/ipv4/icmp.c](https://github.com/torvalds/linux/blob/master/net/ipv4/icmp.c) and `udp_err()` in [net/ipv4/udp.c](https://github.com/torvalds/linux/blob/master/net/ipv4/udp.c), the man pages send(2), recv(2), connect(2), udp(4) and ip(4) of macOS, and [connect](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-connect) and [getsockopt](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-getsockopt) in the docs of Microsoft

### Subject

udp(7) lets a send or a receive of a UDP socket fail with ECONNREFUSED after an earlier datagram, while send(2) does not list it, and the pages of macOS never mention it.
Linux turns an ICMP port unreachable into ECONNREFUSED, and only stores it in a connected socket unless IP_RECVERR is set.
So an unconnected socket never got it in a test, although udp(7) says that errors reach a socket even when it is not connected.
Tests on the three systems showed that macOS and Linux report a pending refusal at the next send or receive, while Windows only reports it at the receive.
A send that reports it sends nothing.
After a connect to another peer, Linux and Windows keep the refusal for the next call, while macOS fails that connect with ECONNREFUSED.
getsockopt() with SO_ERROR clears the refusal on macOS and Linux.
On Windows, only a receive clears it, while SO_ERROR, SIO_UDP_CONNRESET turned off and on, a disconnect and a peek all leave it.

- What it changes: The same program saw a refusal at a send on POSIX and at a receive on Windows, and a reconnect after a refusal failed on macOS only
- What I did: A send or a connect on POSIX that draws the refusal is done again, and the next receive reports it, as [decision 0019](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0019-icmp-errors-on-windows.md) explains
- Revised on December 12, 2026: Nothing is done again, so a send on POSIX gives the refusal and sends nothing, and a connect on macOS gives it, as [decision 0033](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0033-icmp-errors-on-windows.md) records

## ICMP errors on UDP sockets in OpenJDK, libuv, ENet, Go and Rust

> November 27, 2026

- Status: Tested
- Source: the POSIX code of [OpenJDK](https://github.com/openjdk/jdk/blob/master/src/java.base/unix/native/libnio/ch/DatagramDispatcher.c) and its [DatagramChannelImpl.c](https://github.com/openjdk/jdk/blob/master/src/java.base/unix/native/libnio/ch/DatagramChannelImpl.c), [libuv](https://github.com/libuv/libuv/blob/v1.x/src/unix/udp.c), [ENet](https://github.com/lsalzman/enet/blob/master/unix.c), [Go](https://github.com/golang/go/blob/master/src/internal/poll/fd_unix.go) and the [UDP socket of Rust](https://github.com/rust-lang/rust/blob/master/library/std/src/net/udp.rs)

### Subject

Only OpenJDK handles ECONNREFUSED on its own.
It throws PortUnreachableException at a send or a receive of a connected socket, and an unconnected socket retries its receive.
libuv passes every error to its callbacks, folds ENOBUFS into EAGAIN, and only reads the ICMP errors of Linux through IP_RECVERR when the application asks for it.
ENet turns every error into -1, Go only handles EINTR and EAGAIN, and the docs of Rust name neither ICMP nor ConnectionRefused.
None of them sends a datagram again, or keeps an error for a later call.

- What it changes: Every one of them lets a send on POSIX fail with a pending ICMP error that Windows only reports at the receive, and none handles the ICMP errors other than the port unreachable
- What I did: Kept the port unreachable for the next receive, and left the other ICMP errors as they come, as [decision 0019](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0019-icmp-errors-on-windows.md) explains
- Revised on December 12, 2026: A send on POSIX gives the port unreachable of a connected socket too, and sends nothing, as [decision 0033](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0033-icmp-errors-on-windows.md) explains

## Interrupting poll() and WSAPoll()

> November 27, 2026

- Status: Tested
- Source: [WSAPoll](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsapoll) and [HandlerRoutine](https://learn.microsoft.com/en-us/windows/console/handlerroutine) in the docs of Microsoft, and [signal(7)](https://man7.org/linux/man-pages/man7/signal.7.html) of Linux

### Subject

Linux never restarts poll() after a signal handler, even with SA_RESTART, and fails it with EINTR.
WSAPoll() documents no such error and fails when POLLPRI is asked.
Windows runs a Ctrl-C handler in a new thread of the process.

- What it changes: Returning EINTR from a wait would happen on POSIX only, and on every handled signal, not only Ctrl-C
- What I did: The wait goes on for the time left after a signal, as [decision 0020](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0020-waiting-on-one-socket.md) explains, and a POSIX test sends a SIGALRM in the middle of a wait
- Revised on December 13, 2026: The SIGALRM of the test came after the wait on the macOS runners of GitHub, and once after the test restored the default handler, which ended the process. The signal tests now run on Linux only, and a test on Linux also makes poll() fail once with EINTR

## Apple App Review Guidelines, rule 2.5.5

> November 19, 2026

- Status: Deferred to 0.6.0
- Source: Apple [App Review Guidelines](https://developer.apple.com/app-store/review/guidelines/), rule 2.5.5, [IPv6-only networks](https://developer.apple.com/support/ipv6/) and [Supporting IPv6 DNS64/NAT64 Networks](https://developer.apple.com/library/archive/documentation/NetworkingInternetWeb/Conceptual/NetworkingOverview/UnderstandingandPreparingfortheIPv6Transition/UnderstandingandPreparingfortheIPv6Transition.html)

### Subject

The App Store requires apps to work on IPv6-only networks, where getaddrinfo turns an IPv4 literal into a synthesized IPv6 address.

- What it changes: inet_pton parses an IPv4 literal as an IPv4 address, which reaches nothing on such a network
- What I did: Nothing yet. From 0.6.0, a remote peer's address goes through the resolution, even when it is a numeric IP

## AF_UNIX sockets on Windows

> November 19, 2026

- Status: Planned
- Source: [AF_UNIX comes to Windows](https://devblogs.microsoft.com/commandline/af_unix-comes-to-windows/), Microsoft, 2017, and a test of [WSAPoll](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsapoll) on AF_UNIX sockets, on Windows 10.0.26300

### Subject

AF_UNIX works over Winsock since Windows 10 build 17063, for SOCK_STREAM only.
In a test with WSAPoll, these sockets behave like TCP, except that a closed peer gives POLLHUP alone and a connect without a listener fails at once.

- What it changes: The public API can only offer local streams, and the poll has to read POLLHUP as readable and accept a connect that fails at once
- What I did: Local stream and listener sockets join the public API in [decision 0001](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0001-socket-model.md). Local datagrams, SOCK_SEQPACKET and pipes stay out

## Socket APIs of libuv, ENet, SDL_net, Rust, Go, Asio, .NET and Java

> November 19, 2026

- Status: Adopted in [af687ed](https://github.com/VMNL/vmnl-net/commit/af687ed)
- Source: Documentation of [libuv](https://docs.libuv.org/en/v1.x/tcp.html), [ENet](https://github.com/lsalzman/enet), [SDL_net](https://github.com/libsdl-org/SDL_net), Rust [std::net](https://doc.rust-lang.org/std/net/) and [socket2](https://docs.rs/socket2), [Go](https://pkg.go.dev/net), [Asio](https://www.boost.org/doc/libs/1_86_0/doc/html/boost_asio/reference/local__stream_protocol.html), [.NET](https://learn.microsoft.com/en-us/dotnet/api/system.net.endpoint) and [Java](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/net/SocketAddress.html)

### Subject

Some libraries have one generic socket with a base address, like ENet or .NET.
Others type their sockets with an address per family, like Rust or Asio, or around a shared base, like libuv or Go.

- What it changes: A flat list of typed sockets repeats its functions and cannot grow to new families
- What I did: [Decision 0001](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0001-socket-model.md) chose typed families, dispatched through operation tables like the buffers, with options set through setters. The datagram, stream and listener sockets follow it, and the Handle base comes with the poll of 0.6.0

## RFC 8085

> November 18, 2026

- Status: Planned
- Source: [RFC 8085](https://www.rfc-editor.org/rfc/rfc8085)

### Subject

Without path MTU discovery, a UDP datagram should fit an IP packet of 576 bytes in IPv4 and 1280 in IPv6, since some NATs and firewalls drop fragments.

- What it changes: Without discovery, a datagram carries at most 1232 bytes over IPv6, after the 40-byte IPv6 header and the 8-byte UDP header
- What I did: The header of the datagram sockets gives the sizes that avoid fragmentation, and the fragmentation of 0.7.0 splits the reliable messages larger than the path MTU

## RFC 896

> November 18, 2026

- Status: Tested
- Source: [RFC 896](https://www.rfc-editor.org/rfc/rfc896), benchmarks on Linux, tests on Linux and macOS, and the TCP sockets of Go and Node.js

### Subject

Nagle's algorithm holds new small segments while sent data is unacknowledged.
Go disables the algorithm on every TCP connection, while Node.js keeps it unless asked.

- What it changes: A small TCP write, like a game input, can wait for the previous one's acknowledgment, and an accept could fail on macOS only
- What I did: TCP sockets start without the algorithm, at their creation and their accept, and a setter brings it back, as [decision 0023](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0023-nagle-algorithm.md) explains
- Revised on December 12, 2026: macOS no longer refuses the option after a reset, as its stream sockets set SONPX_SETOPTSHUT, which the accepted sockets inherit, as [decision 0029](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0029-connection-of-stream-sockets.md) explains

## Porting socket applications to Winsock

> November 8, 2026

- Status: Adopted in [af687ed](https://github.com/VMNL/vmnl-net/commit/af687ed)
- Source: [Porting socket applications to Winsock](https://learn.microsoft.com/en-us/windows/win32/winsock/porting-socket-applications-to-winsock)

### Subject

Winsock differs from BSD sockets in details like the socket type, an unsigned `SOCKET`, and `closesocket()` instead of `close()`.

- What it changes: The socket wrapper has to hide these differences
- What I did: The system socket hides them behind one internal API, as [decision 0031](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0031-system-socket.md) explains

## The high-resolution timer API

> November 1, 2026

- Status: Adopted in [4446f5c](https://github.com/VMNL/vmnl-net/commit/4446f5c)
- Source: [The high-resolution timer API](https://lwn.net/Articles/167897/) by Jonathan Corbet (LWN, 2006)

### Subject

In the high-resolution timers of Linux, a late periodic timer counts the periods it missed, and a cancel cannot stop a timer while its callback runs.

- What it changes: The library's timers have to settle what a late periodic timer reports, and whether a callback can stop its own timer
- What I did: The timer rework passes the callback how late it runs instead of a count of missed periods, keeps periodic timers in phase, and lets a callback stop, start or destroy any timer, its own included

## Reinventing the timer wheel

> October 17, 2026

- Status: Planned
- Source: [Reinventing the timer wheel](https://lwn.net/Articles/646950/) by Jonathan Corbet (LWN, 2015)

### Subject

Linux dropped the cascading of its timer wheel and gave up accuracy, since timeouts are almost always canceled before they expire.

- What it changes: A network library's timeouts, like retransmissions, are mostly canceled too, so the model is worth a look
- What I did: The timer benchmarks rule out the sorted list for deadlines out of order, so the next step prototypes a wheel against a heap, in [decision 0012](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0012-timer-structure.md)

## Hashed and Hierarchical Timing Wheels

> October 17, 2026

- Status: Planned
- Source: [Hashed and Hierarchical Timing Wheels](http://www.cs.columbia.edu/~nahum/w6998/papers/sosp87-timing-wheels.pdf) by George Varghese and Tony Lauck (SOSP, 1987)

### Subject

A timer wheel starts and stops a timer in constant time, where a sorted list has to find the place of each new deadline.

- What it changes: The library's sorted list searches from its back, so it can walk all its timers on each start unless their timeouts are equal
- What I did: The benchmarks confirmed it on the reference machine, as [decision 0011](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0011-sorted-list-of-timers.md) measures, so a wheel and a heap come next in [decision 0012](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0012-timer-structure.md), measured with the same benchmarks

## Polling APIs of libuv, ENet and mio

> November 25, 2026

- Status: Deferred to 0.6.0
- Source: Documentation of [libuv](https://docs.libuv.org/en/v1.x/design.html) and its [streams](https://docs.libuv.org/en/v1.x/stream.html), the [header of ENet](https://github.com/lsalzman/enet/blob/master/include/enet/enet.h) and the [Poll of mio](https://docs.rs/mio/latest/mio/struct.Poll.html)

### Subject

All three keep the watched sockets in one object.
libuv runs its timers and its I/O poll in the same loop iteration, over epoll, kqueue or IOCP, and reports through callbacks like the read callback of `uv_read_start()`.
ENet's `enet_host_service()` returns one event at a time, a connect, a disconnect or a receive.
mio registers each socket with a token and an interest, then `poll()` fills a list of events, and its page says nothing about timers.

- What it changes: A wait on many sockets needs an object that keeps them, and a library with timers runs them in the same loop
- What I did: [Decision 0014](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0014-polling.md) proposes a reactor inside the context, with events for the application and callbacks per type of event

## recvmmsg, sendmmsg, WSARecvMsg and Registered I/O

> November 26, 2026

- Status: Deferred to 0.6.0
- Source: [recvmmsg(2)](https://man7.org/linux/man-pages/man2/recvmmsg.2.html) and [sendmmsg(2)](https://man7.org/linux/man-pages/man2/sendmmsg.2.html) on man7.org, [WSARecvMsg](https://learn.microsoft.com/en-us/windows/win32/api/mswsock/nc-mswsock-lpfn_wsarecvmsg) and [Registered I/O](https://learn.microsoft.com/en-us/previous-versions/windows/it-pro/windows-server-2012-r2-and-2012/hh997032(v=ws.11)) in the docs of Microsoft

### Subject

recvmmsg and sendmmsg move several datagrams in one system call, since Linux 2.6.33 and 3.0.
The SDK of macOS declares neither.
WSARecvMsg receives one datagram with its control data, like IP_PKTINFO, through a pointer that WSAIoctl gives.
Registered I/O queues sends and receives on registered buffers and reports them through completion queues, since Windows Server 2012.

- What it changes: Batching saves system calls on a busy UDP socket, but only on Linux, and one call then receives several datagrams, each with its own address and size. Registered I/O reports finished operations instead of ready sockets, unlike the poll of [decision 0014](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0014-polling.md). WSARecvMsg only adds control data, which no feature needs yet
- What I did: Kept sendmsg and recvmsg on POSIX, and WSASendTo and WSARecvFrom on Windows, one datagram per call. Batching waits for the UDP benchmarks and for the poll of 0.6.0

## DNS RFCs and the DNS configuration of macOS

> November 22, 2026

- Status: Deferred to 0.6.0
- Source: [RFC 1035](https://www.rfc-editor.org/rfc/rfc1035), [RFC 3596](https://www.rfc-editor.org/rfc/rfc3596), [RFC 7766](https://www.rfc-editor.org/rfc/rfc7766), [RFC 7050](https://www.rfc-editor.org/rfc/rfc7050), [RFC 6052](https://www.rfc-editor.org/rfc/rfc6052) and the [notice that configd writes in /etc/resolv.conf](https://github.com/apple-oss-distributions/configd/blob/585b7f2fca293f4642d21d15c5daf187f63c4796/Plugins/IPMonitor/ip_plugin.c#L5893-L5897)

### Subject

The DNS protocol itself is small, with queries over UDP and a fallback to TCP.
The system resolver does much more.
macOS reads its DNS settings from configd and ignores `/etc/resolv.conf`, and on IPv6-only networks it builds IPv6 addresses for IPv4 literals from the NAT64 prefix.

- What it changes: Our own resolver would redo the system's work rather than the protocol. It would read each system's DNS settings and build the NAT64 addresses, and lose mDNS, VPN split DNS and the system's encrypted DNS
- What I did: Option 2 of [decision 0005](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0005-dns-resolution.md)

## c-ares

> November 19, 2026

- Status: Deferred to 0.6.0
- Source: c-ares [options](https://c-ares.org/docs/ares_init_options.html), [ares_process](https://c-ares.org/docs/ares_process.html), [ares_timeout](https://c-ares.org/docs/ares_timeout.html), [ares_reinit](https://c-ares.org/docs/ares_reinit.html), its configuration readers for [Linux](https://github.com/c-ares/c-ares/blob/main/src/lib/ares_sysconfig_files.c), [macOS](https://github.com/c-ares/c-ares/blob/main/src/lib/ares_sysconfig_mac.c) and [Windows](https://github.com/c-ares/c-ares/blob/main/src/lib/ares_sysconfig_win.c), and its [license](https://github.com/c-ares/c-ares/blob/main/LICENSE.md)

### Subject

c-ares is a DNS stub resolver under MIT with no event loop of its own.
The application adds its sockets to its own poll, and calls c-ares when they are ready or when its next timeout expires.
It reads the system settings on Linux, macOS and Windows, and `ares_reinit()` reloads them, from a background thread when c-ares is built thread-safe.

- What it changes: Its sockets and timeouts fit a context's poll and timers. Built without threads, it could run the 0.6.0 DNS on the application's thread
- What I did: Option 4 of [decision 0005](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0005-dns-resolution.md)

## getaddrinfo_a, GetAddrInfoExW and musl

> November 19, 2026

- Status: Rejected
- Source: [getaddrinfo_a(3)](https://man7.org/linux/man-pages/man3/getaddrinfo_a.3.html), [GetAddrInfoExW](https://learn.microsoft.com/en-us/windows/win32/api/ws2tcpip/nf-ws2tcpip-getaddrinfoexw) and the [network sources of musl](https://git.musl-libc.org/cgit/musl/tree/src/network)

### Subject

When an asynchronous resolution completes, glibc notifies the application with a signal or a new thread, and Windows signals an event or calls a routine.
musl has no getaddrinfo_a.

- What it changes: None of them gives a socket to poll, so the DNS would differ on each system
- What I did: Dropped from the DNS approaches

## resolv.conf(5)

> November 19, 2026

- Status: Deferred to 0.6.0
- Source: [resolv.conf(5)](https://man7.org/linux/man-pages/man5/resolv.conf.5.html)

### Subject

glibc waits 5 s for a name server before retrying, and tries twice by default.

- What it changes: A blocking getaddrinfo can freeze a game's loop for seconds, against the README's non-blocking promise
- What I did: Nothing yet. [Decision 0005](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0005-dns-resolution.md) weighs it for 0.6.0

## RFC 8305

> November 19, 2026

- Status: Deferred to 0.6.0
- Source: [RFC 8305](https://www.rfc-editor.org/rfc/rfc8305)

### Subject

Happy Eyeballs starts connecting without waiting for both DNS answers, and staggers its connection attempts by 250 ms.

- What it changes: Connection racing fits one thread with non-blocking connects, a timer and the poll, but a blocking resolution delays it
- What I did: Compared four DNS approaches in [decision 0005](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0005-dns-resolution.md)

## OpenSSL

> November 20, 2026

- Status: Deferred to 0.8.0
- Source: OpenSSL [SSL_get_error](https://docs.openssl.org/3.0/man3/SSL_get_error/), [1.1.1 notes](https://openssl-library.org/news/openssl-1.1.1-notes/index.html), [release strategy](https://openssl-library.org/policies/releasestrat/index.html), [license](https://github.com/openssl/openssl/blob/master/LICENSE.txt), [INSTALL.md](https://github.com/openssl/openssl/blob/master/INSTALL.md) and [OPENSSL_malloc](https://docs.openssl.org/3.5/man3/OPENSSL_malloc/)

### Subject

On a non-blocking socket, reads, writes and the handshake return `SSL_ERROR_WANT_READ` or `SSL_ERROR_WANT_WRITE` until the socket is ready.
`CRYPTO_set_mem_functions()` replaces its allocator for the whole process, and its build needs Perl.

- What it changes: The handshake can progress inside the poll loop without a thread, and its allocations can go through the library's allocator, but it builds outside CMake
- What I did: Option 1 of [decision 0006](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0006-tls-library.md)

## BearSSL

> November 20, 2026

- Status: Deferred to 0.8.0
- Source: BearSSL [API](https://bearssl.org/api1.html), [TLS 1.3 status](https://bearssl.org/tls13.html), [change log](https://bearssl.org/changelog.html) and [license](https://bearssl.org/gitweb/?p=BearSSL;a=blob_plain;f=LICENSE.txt;hb=HEAD)

### Subject

BearSSL does no I/O and no dynamic allocation, as the caller pushes and pulls plain data and records itself.
It has no TLS 1.3 and no release since 0.6 in August 2018.

- What it changes: A TLS decorator could pass its records through any Stream and its memory through the library's allocator, but a security library without fixes for years is a risk
- What I did: Option 2 of [decision 0006](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0006-tls-library.md), with that caveat

## Monotonic clocks during sleep

> December 17, 2026

- Status: Adopted in [a14b3f8](https://github.com/VMNL/vmnl-net/commit/a14b3f8)
- Source: [clock_gettime(2)](https://man7.org/linux/man-pages/man2/clock_gettime.2.html) on man7.org, [clock_gettime(3)](https://keith.github.io/xcode-man-pages/clock_gettime.3.html) of macOS, and [Acquiring high-resolution time stamps](https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps) in the docs of Microsoft

### Subject

The CLOCK_MONOTONIC of Linux stops while the system is suspended, while CLOCK_BOOTTIME also counts that time.
The CLOCK_MONOTONIC of macOS keeps counting while the system is asleep, unlike CLOCK_UPTIME_RAW.
QueryPerformanceCounter on Windows counts the ticks since boot, sleep and hibernation included, unlike QueryUnbiasedInterruptTime.

- What it changes: A deadline taken before a sleep expires on waking, on every system
- What I did: vmnl_net_clock_now() reads CLOCK_BOOTTIME where the system has it, CLOCK_MONOTONIC elsewhere, and QueryPerformanceCounter on Windows

## Concurrent Winsock startup

> December 17, 2026

- Status: Tested
- Source: [WSAStartup](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-wsastartup) and [WSACleanup](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-wsacleanup) in the docs of Microsoft, and a test on Windows 11

### Subject

An application can call WSAStartup several times, and each successful call needs its own WSACleanup, but the docs say nothing of concurrent calls.
A test ran 8 threads that each created a context and a UDP socket, then destroyed both, 20,000 times, 3 times over.
No call failed, and a socket created after the threads failed, as no context was left to keep Winsock started.

- What it changes: Each thread of an application can create and destroy its own context
- What I did: The header of the contexts states it, with the other rules on threads
