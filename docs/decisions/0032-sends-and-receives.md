# 0032 Sends and receives

- Date: December 17, 2026
- Status: accepted, supersedes [0018](0018-sends-and-receives.md)

**Context and problem**

The system socket sends and receives buffer views.
The system calls behave differently on a call with no view, on a datagram larger than the views, on a half-closed connection and on a send with no address.
[Decision 0018](0018-sends-and-receives.md) made this choice, then two completions and a revision changed its checks, so this decision gives the current choice in one place.

**Options considered**

1. Pass each system's behavior through, and document the differences.
2. Give one behavior on every system, and convert where a system differs.

**Option chosen**

Option 2, for the cases that [decision 0030](0030-behaviors-across-systems.md) keeps, and option 1 for the others.

- Sends and receives pass the views to the system without a copy, as [decision 0015](0015-buffer-view-layout.md) explains, through `sendmsg()` and `recvmsg()` on POSIX and `WSASendTo()` and `WSARecvFrom()` on Windows. The send and the receive of a connected socket call the datagram functions with no address.
- A call with no view, or with more than `VMNL_NET_SOCKET_MAX_VIEWS` views, 1024, the `IOV_MAX` of Linux and macOS, fails with `VMNL_NET_EINVAL`.
- A datagram larger than the views fails with `VMNL_NET_EMSGSIZE`. The views hold its start, and its end is lost.
- The shutdown only closes the sending side, with `SHUT_WR` or `SD_SEND`, so the peer reads the bytes sent, then the end of the stream.
- `EDESTADDRREQ` and `WSAEDESTADDRREQ` translate to `VMNL_NET_ENOTCONN`, the code that Windows already gives for a send with no address on a socket that is not connected.
- A send to an address on a connected socket fails with `VMNL_NET_EISCONN`, without a system call.
- A send of an empty datagram returns 0 with success, and the receiver gets an empty datagram.
- A receive on an unbound datagram socket fails with `VMNL_NET_EAGAIN`.
- A datagram of up to `VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE` bytes, 65507, the UDP limit of IPv4, passes whatever the version of the peer, and an IPv6 datagram up to 65527 bytes. A datagram socket on macOS starts with a send buffer of 65536 bytes, as its default refused larger datagrams.
- The total size of the views, and views of 0 bytes at a receive, get the answer of the system, which the headers of the sockets list.

**Reason**

An application writes one code path for the cases it meets in normal use, and the same test gives the same results on Linux, macOS and Windows.
A cut length with success everywhere was rejected, as the application could not tell a cut datagram from a whole one.
Closing the receiving side was rejected, as Windows resets the connection when bytes arrive after `SD_RECEIVE`, unlike POSIX.
The [research log](../watch.md#datagram-inputs-that-the-systems-treat-differently) gives the answers of each system.

**Consequences accepted**

- A datagram larger than the views loses its end.
- The receiving side stays open until the socket closes.
- A send of more than `INT_MAX` bytes fails with `VMNL_NET_EINVAL` on macOS, and a send of 2 GiB with `VMNL_NET_ENOBUFS` on Windows.
- A receive into views of 0 bytes loses a datagram that holds bytes with `VMNL_NET_EMSGSIZE`, and an empty one too on macOS.
- Batching with `recvmmsg()` or Registered I/O is deferred to 0.6.0, as the [research log](../watch.md) explains.
