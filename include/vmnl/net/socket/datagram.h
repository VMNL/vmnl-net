/**
 * \file datagram.h
 *
 * \defgroup SocketDatagram Datagram socket
 * \addtogroup SocketDatagram
 * \brief Sockets that send and receive whole datagrams, behind one API for every type, like UDP.
 *
 * A datagram socket is created with a type, like #VMNL_NET_SOCKET_DATAGRAM_UDP, and every function then works the same whatever the type.
 * A datagram is sent whole or not at all, and keeps its boundaries, but it may arrive out of order, twice or never.
 * A datagram socket never blocks, so a call that would wait fails with #VMNL_NET_EAGAIN.
 * The system takes a datagram of up to #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes, the limit of IPv4, whatever the version of the peer, but the network may lose a datagram that large, as below.
 * IPv6 takes up to 65527 bytes, while macOS accepts a larger send without an error and loses it.
 * A datagram larger than the path MTU, the largest packet that the network between the peers carries, is split into IP fragments.
 * The loss of one fragment loses the whole datagram, and some NATs and firewalls drop fragments.
 * Without a measurement of the path, [RFC 8085](https://www.rfc-editor.org/rfc/rfc8085#section-3.2) advises IPv4 packets of at most 576 bytes and IPv6 packets of at most 1280 bytes, so at most 548 bytes of data over IPv4 and 1232 over IPv6, without IP options or IPv6 extension headers.
 * An IPv6 socket also reaches IPv4 peers, through their address mapped as ::ffff:a.b.c.d.
 *
 * \attention A context **MUST** exist while a datagram socket is open, as a context starts Winsock, the sockets of Windows.
 *
 * \par Choosing a send and a receive
 * - The views functions send and receive through views of any memory, like an array of the application, which is enough for a datagram, as it goes out and comes in whole.
 * - The buffer functions send the stored bytes of a buffer, and receive after them, which needs #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE free bytes, so a flat or ring buffer smaller than that fails with #VMNL_NET_ENOBUFS.
 * - The functions ending in _to take the address of the peer, which a socket without a peer needs, and the ones ending in _from give the address of the sender.
 * .
 *
 * \par Types
 * The type is picked at creation, and an option that a type lacks fails with #VMNL_NET_ENOTSUP.
 *
 * \if MAN
 * The HTML documentation compares the types in a table.
 * \else
 * |                | UDP                                             |
 * |----------------|-------------------------------------------------|
 * | Network        | IPv4 or IPv6                                    |
 * | Broadcast      | Yes, through the mapped IPv4 broadcast for IPv6 |
 * | System buffers | Yes                                             |
 * \endif
 *
 * \par Creating a UDP socket
 * The IP version of the socket comes from its address, with vmnl_net_address_version().
 * \snippet{trimleft} example_socket_datagram_basics.c create_socket
 *
 * \par Sending a datagram
 * \snippet{trimleft} example_socket_datagram_basics.c send_datagram
 *
 * \par Receiving a datagram
 * \snippet{trimleft} example_socket_datagram_basics.c receive_datagram
 *
 * \see \ref example_socket_datagram_basics.c
 *
 * \par Differences between systems
 * The \ref Socket page lists the differences that the families share.
 * \if MAN
 * The HTML documentation lists them in a table.
 * \else
 * | Case | Linux | macOS | Windows |
 * |------|-------|-------|---------|
 * | A connect to 255.255.255.255 without vmnl_net_socket_datagram_set_broadcast() | Fails | Succeeds, then the sends fail | Succeeds, and so do the sends |
 * | A send to 255.255.255.255 without vmnl_net_socket_datagram_set_broadcast(), through vmnl_net_socket_datagram_send_to() | Fails | Fails | Fails from an IPv4 socket, sent from an IPv6 one to ::ffff:255.255.255.255 |
 * | A send on a socket connected to 255.255.255.255, once the broadcast is cleared | Goes on from an IPv4 socket, fails from an IPv6 one | Fails | Goes on |
 * | A bind of an IPv6 socket to the wildcard, on the port of an IPv4 socket on the wildcard | Fails with #VMNL_NET_EADDRINUSE | Succeeds | Fails with #VMNL_NET_EADDRINUSE |
 * | A bind to 255.255.255.255 | Succeeds | Fails with #VMNL_NET_EADDRNOTAVAIL | Fails with #VMNL_NET_EADDRNOTAVAIL |
 * | A connect to a wildcard address | Connects to the host itself | Connects to the host itself | Fails with #VMNL_NET_EADDRNOTAVAIL |
 * | A refusal, at a connect to another peer | Kept and given at a later call | Given by the connect, which connects the socket anyway | Kept and given at a later call |
 * | A send to a wildcard address | Reaches the host itself | Fails with #VMNL_NET_EHOSTUNREACH | Fails with #VMNL_NET_EADDRNOTAVAIL |
 * | A send to port 0 | Fails | Fails from an IPv6 socket, sent from an IPv4 one | Sent |
 * \endif
 * @{
 */

#ifndef VMNL_NET_SOCKET_DATAGRAM_H
#define VMNL_NET_SOCKET_DATAGRAM_H

#include <vmnl/net/address.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/handle.h>
#include <vmnl/net/socket.h>

#define VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE 65507 /*!< Most bytes of a datagram over IPv4, and so the size that passes whatever the version of the peer. */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Opaque datagram socket, of any type.
 * \attention A socket **MUST** be used by one thread at a time, as it has no lock.
 */
typedef struct VmnlNetSocketDatagram VmnlNetSocketDatagram;

/**
 * \brief Type of a datagram socket, see the types of the \ref SocketDatagram module.
 */
typedef uint32_t VmnlNetSocketDatagramType;

#define VMNL_NET_SOCKET_DATAGRAM_UDP UINT32_C(1) /*!< UDP over IPv4 or IPv6. */

/**
 * \brief Creates a datagram socket.
 * \param type Type of the socket, #VMNL_NET_SOCKET_DATAGRAM_UDP.
 * \param version IP version of the socket, #VMNL_NET_ADDRESS_IPV4 or #VMNL_NET_ADDRESS_IPV6.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p type or \p version is unknown.
 * - #VMNL_NET_ENOMEM: memory allocation failure.
 * - #VMNL_NET_EAFNOSUPPORT: the host does not support \p version, like IPv6 without IPv6.
 * - #VMNL_NET_EMFILE: no descriptor is left for the process.
 * - #VMNL_NET_ENFILE: no file is left for the system, on POSIX.
 * - #VMNL_NET_ENOBUFS: the system lacks memory.
 * - #VMNL_NET_EACCES: the system denies the creation, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return Created socket on success, NULL otherwise.
 */
VMNL_NET_API VMNL_NET_NODISCARD VmnlNetSocketDatagram *vmnl_net_socket_datagram_create(VmnlNetSocketDatagramType type, VmnlNetAddressVersion version, VmnlNetError *error);

/**
 * \brief Gets the native handle of a datagram socket, to watch it with the system's own calls.
 * \param netsock Socket to read.
 * \return Native handle, a SOCKET on Windows and a file descriptor elsewhere.
 * \attention
 * - The handle **MUST** not be closed, as the socket owns it.
 * - The peer of the socket **MUST** only change through vmnl_net_socket_datagram_connect(), as the library keeps it to refuse a send to an address on a connected socket on every system.
 * - The handle **MUST** stay non-blocking, as no function of the socket blocks.
 */
VMNL_NET_API VmnlNetHandle vmnl_net_socket_datagram_handle(const VmnlNetSocketDatagram *netsock);

/**
 * \brief Gets the local address of a datagram socket.
 * \param netsock Socket to read.
 * \param address Local address, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p netsock is not bound yet, on Windows.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Gives the port the system chose after a bind to #VMNL_NET_ADDRESS_ANY_PORT, or after the first send of an unbound socket.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_local_address(const VmnlNetSocketDatagram *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Gets the address of the peer of a connected datagram socket.
 * \param netsock Socket to read.
 * \param address Address of the peer, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock is not connected.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_peer_address(const VmnlNetSocketDatagram *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Lets a datagram socket send to a broadcast address, like 255.255.255.255.
 * \param netsock Socket to set.
 * \param enabled true to allow the broadcast, false to forbid it.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock has no broadcast.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark An IPv6 socket broadcasts to IPv4 peers through ::ffff:255.255.255.255, as IPv6 itself has no broadcast.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_set_broadcast(VmnlNetSocketDatagram *netsock, bool enabled, VmnlNetError *error);

/**
 * \brief Sets the size of the receive buffer that the system keeps for a datagram socket.
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock has no system buffer.
 * - #VMNL_NET_EINVAL: \p size is 0 or greater than INT_MAX.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_set_receive_buffer_size(VmnlNetSocketDatagram *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Sets the size of the send buffer that the system keeps for a datagram socket.
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock has no system buffer.
 * - #VMNL_NET_EINVAL: \p size is 0 or greater than INT_MAX.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \attention \p size **MUST** stay at least the size of the largest datagram sent, as macOS refuses a datagram larger than its send buffer.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_set_send_buffer_size(VmnlNetSocketDatagram *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Sets the receive limit of a datagram socket, the most bytes that a receive into a buffer lets it store.
 *
 * The limit keeps peers from taking the memory of the host through a dynamic or chunked buffer.
 * It is #VMNL_NET_SOCKET_RECEIVE_LIMIT on a created socket, and at least #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, so that an empty buffer always holds the largest datagram.
 * A socket at its limit stays readable, and each receive gives #VMNL_NET_ENOBUFS until the application consumes bytes of the buffer.
 * vmnl_net_socket_datagram_receive_views() and vmnl_net_socket_datagram_receive_from_views() ignore the limit.
 * \param netsock Socket to set.
 * \param size Most bytes that a buffer stores after a receive, raised to #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE when lower.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p size is 0.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_set_receive_limit(VmnlNetSocketDatagram *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Binds a datagram socket to a local address.
 * \param netsock Socket to bind.
 * \param address Local address, with #VMNL_NET_ADDRESS_ANY_PORT to let the system choose the port.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is IPv6 and \p netsock is IPv4.
 * - #VMNL_NET_EADDRINUSE: another socket holds \p address, or no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT on Linux.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address does not belong to the host, or no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT on macOS.
 * - #VMNL_NET_EACCES: the port needs privileges, like a port below 1024 on Linux, or on an address other than the wildcard on macOS, or, on Windows, a socket on the wildcard holds the port and \p address is a specific address of its version, or the IPv4 wildcard while that socket is an IPv6 one.
 * - #VMNL_NET_EINVAL: \p netsock is already bound, or a link-local \p address has scope 0 on Linux or a scope naming no interface on macOS.
 * - #VMNL_NET_FSYSTEM: a link-local \p address has a scope naming no interface, on Linux.
 * - #VMNL_NET_ENOBUFS: no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT, on Windows.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_bind(VmnlNetSocketDatagram *netsock, const VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Sets the peer of a datagram socket.
 *
 * A datagram socket has no connection, so the call sends nothing.
 * vmnl_net_socket_datagram_send() and vmnl_net_socket_datagram_send_views() then send to the peer, and the socket only receives its datagrams.
 * A datagram sent to a closed port makes a later call fail with #VMNL_NET_ECONNREFUSED on a connected socket, which an unconnected socket never reports.
 * \param netsock Socket to connect.
 * \param address Address of the peer.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is IPv6 and \p netsock is IPv4.
 * - #VMNL_NET_EACCES: \p address is a broadcast address like 255.255.255.255 or 192.168.1.255 without vmnl_net_socket_datagram_set_broadcast(), on Linux.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address is a wildcard like 0.0.0.0 on Windows, or its port is 0 on macOS.
 * - #VMNL_NET_ECONNREFUSED: a datagram sent earlier found no receiver, on macOS, which connects the socket anyway.
 * - #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH: no route reaches \p address.
 * - #VMNL_NET_EINVAL: a link-local \p address has a scope naming no interface, on macOS.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_datagram_connect(VmnlNetSocketDatagram *netsock, const VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Waits until a datagram socket can receive or send.
 *
 * A datagram waiting makes the socket readable, and room in the system's send buffer makes it writable.
 * An error waiting for the next call makes the socket ready for every event asked, so the next receive reports it, and the next send too on POSIX.
 * \param netsock Socket to wait for.
 * \param events Events to wait for, #VMNL_NET_SOCKET_READABLE, #VMNL_NET_SOCKET_WRITABLE or both.
 * \param timeout Nanoseconds to wait, 0 to check without waiting, #VMNL_NET_CLOCK_INF to wait without limit.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ETIMEDOUT: none of \p events came within \p timeout.
 * - #VMNL_NET_EINVAL: \p events is 0 or holds an unknown event.
 * - #VMNL_NET_ENOMEM, #VMNL_NET_ENOBUFS, or #VMNL_NET_EAGAIN on macOS: the system lacks memory.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return Events of \p events that came, 0 on failure.
 */
VMNL_NET_API VmnlNetSocketEvents vmnl_net_socket_datagram_wait_for(const VmnlNetSocketDatagram *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error);

/**
 * \brief Sends the stored bytes of a buffer as one datagram to the peer of a connected datagram socket.
 * \param netsock Socket to send on, connected with vmnl_net_socket_datagram_connect().
 * \param buffer Buffer whose stored bytes form the datagram, dropped from it once sent.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p buffer is empty, while vmnl_net_socket_datagram_send_views() sends an empty datagram.
 * - Any error of vmnl_net_socket_datagram_send_views().
 * \return Number of bytes sent and dropped from \p buffer, all its stored bytes, 0 on failure.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_send(VmnlNetSocketDatagram *netsock, VmnlNetBuffer *buffer, VmnlNetError *error);

/**
 * \brief Sends the bytes of views as one datagram to the peer of a connected datagram socket.
 * \param netsock Socket to send on, connected with vmnl_net_socket_datagram_connect().
 * \param views Bytes of the datagram, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock is not connected.
 * - #VMNL_NET_EMSGSIZE: the datagram is too large, like more than #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes over IPv4.
 * - #VMNL_NET_EAGAIN: the system's send buffer is full.
 * - #VMNL_NET_ECONNREFUSED: an earlier datagram found no receiver, on POSIX, as Windows reports it at the receive only.
 * - #VMNL_NET_EACCES: the peer is a broadcast address and the broadcast is off, on an IPv6 socket of Linux.
 * - #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH: no route reaches the peer.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory.
 * - Any other translated system error.
 * \return Number of bytes sent, the whole datagram, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_send_views(VmnlNetSocketDatagram *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error);

/**
 * \brief Sends the stored bytes of a buffer as one datagram to an address.
 * \param netsock Socket to send on.
 * \param address Address of the recipient.
 * \param buffer Buffer whose stored bytes form the datagram, dropped from it once sent.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p buffer is empty, while vmnl_net_socket_datagram_send_to_views() sends an empty datagram.
 * - Any error of vmnl_net_socket_datagram_send_to_views().
 * \return Number of bytes sent and dropped from \p buffer, all its stored bytes, 0 on failure.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_send_to(VmnlNetSocketDatagram *netsock, const VmnlNetAddress *address, VmnlNetBuffer *buffer, VmnlNetError *error);

/**
 * \brief Sends the bytes of views as one datagram to an address.
 * \param netsock Socket to send on.
 * \param address Address of the recipient.
 * \param views Bytes of the datagram, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is IPv6 and \p netsock is IPv4.
 * - #VMNL_NET_EMSGSIZE: the datagram is too large, like more than #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes over IPv4.
 * - #VMNL_NET_EAGAIN: the system's send buffer is full, or no ephemeral port is left for an unbound socket on Linux.
 * - #VMNL_NET_EACCES: \p address is a broadcast address like 255.255.255.255 or 192.168.1.255 without vmnl_net_socket_datagram_set_broadcast(), or a prohibit route reaches it, on Linux.
 * - #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH: no route reaches \p address.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address is a wildcard like 0.0.0.0 on Windows, its port is 0 on an IPv6 socket on macOS, or the local address is no longer available on macOS.
 * - #VMNL_NET_EISCONN: \p netsock is connected, even when its connect failed with #VMNL_NET_ECONNREFUSED on macOS.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS, or the port of \p address is 0 or a blackhole route reaches \p address on Linux.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory.
 * - Any other translated system error.
 * \return Number of bytes sent, the whole datagram, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_send_to_views(VmnlNetSocketDatagram *netsock, const VmnlNetAddress *address, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error);

/**
 * \brief Receives one datagram into a buffer, without the address of its sender.
 *
 * The receive needs #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE free bytes, so a dynamic or chunked buffer grows when it lacks them.
 * It fills the free space that vmnl_net_buffer_prepare() gives, until \p buffer stores the receive limit of \p netsock, see vmnl_net_socket_datagram_set_receive_limit().
 * vmnl_net_socket_datagram_receive_views() receives into less space, like a small flat or ring buffer.
 * The return value tells where each datagram ends in \p buffer.
 * \param netsock Socket to receive from.
 * \param buffer Buffer that stores the datagram after its stored bytes.
 * \param error Error code of the call, nullable, but needed to tell an empty datagram from a failure:
 * - #VMNL_NET_ENOBUFS: the receive limit of \p netsock leaves fewer than #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes, or \p buffer is flat or ring and lacks them, and the datagram stays waiting.
 * - #VMNL_NET_ENOMEM: \p buffer could not grow.
 * - #VMNL_NET_EMSGSIZE: the datagram was larger than the free space, which only an IPv6 datagram of more than #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes can be, and it is lost.
 * - Any error of vmnl_net_socket_datagram_receive_views().
 * \return Number of bytes of the datagram stored in \p buffer, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 * \remark The system also gives #VMNL_NET_ENOBUFS when it lacks memory on POSIX, so a full buffer is told apart with vmnl_net_buffer_size(), vmnl_net_buffer_capacity() and the receive limit.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_receive(VmnlNetSocketDatagram *netsock, VmnlNetBuffer *buffer, VmnlNetError *error);

/**
 * \brief Receives one datagram into views, without the address of its sender.
 * \param netsock Socket to receive from.
 * \param views Space to fill, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable, but needed to tell an empty datagram from a failure:
 * - #VMNL_NET_EAGAIN: no datagram is waiting, an unbound socket included.
 * - #VMNL_NET_EMSGSIZE: the datagram was larger than \p views, which hold its start while its end is lost.
 * - #VMNL_NET_ECONNREFUSED: an earlier datagram found no receiver, on a connected socket.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on POSIX.
 * - Any other translated system error.
 * \return Number of bytes of the datagram, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 * \attention \p views **MUST** hold at least one byte, as views of 0 bytes lose a datagram that holds bytes with #VMNL_NET_EMSGSIZE, and an empty one too on macOS.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_receive_views(VmnlNetSocketDatagram *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error);

/**
 * \brief Receives one datagram into a buffer, and the address of its sender.
 *
 * The receive needs #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE free bytes, so a dynamic or chunked buffer grows when it lacks them.
 * It fills the free space that vmnl_net_buffer_prepare() gives, until \p buffer stores the receive limit of \p netsock, see vmnl_net_socket_datagram_set_receive_limit().
 * vmnl_net_socket_datagram_receive_from_views() receives into less space, like a small flat or ring buffer.
 * The return value tells where each datagram ends in \p buffer.
 * \param netsock Socket to receive from.
 * \param buffer Buffer that stores the datagram after its stored bytes.
 * \param address Address of the sender, unchanged on failure.
 * \param error Error code of the call, nullable, but needed to tell an empty datagram from a failure:
 * - #VMNL_NET_ENOBUFS: the receive limit of \p netsock leaves fewer than #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes, or \p buffer is flat or ring and lacks them, and the datagram stays waiting.
 * - #VMNL_NET_ENOMEM: \p buffer could not grow.
 * - #VMNL_NET_EMSGSIZE: the datagram was larger than the free space, which only an IPv6 datagram of more than #VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE bytes can be, and it is lost.
 * - Any error of vmnl_net_socket_datagram_receive_from_views().
 * \return Number of bytes of the datagram stored in \p buffer, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 * \remark The system also gives #VMNL_NET_ENOBUFS when it lacks memory on POSIX, so a full buffer is told apart with vmnl_net_buffer_size(), vmnl_net_buffer_capacity() and the receive limit.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_receive_from(VmnlNetSocketDatagram *netsock, VmnlNetBuffer *buffer, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Receives one datagram into views, and the address of its sender.
 * \param netsock Socket to receive from.
 * \param views Space to fill, in order.
 * \param nviews Number of elements of \p views.
 * \param address Address of the sender, unchanged on failure.
 * \param error Error code of the call, nullable, but needed to tell an empty datagram from a failure:
 * - #VMNL_NET_EAGAIN: no datagram is waiting, an unbound socket included.
 * - #VMNL_NET_EMSGSIZE: the datagram was larger than \p views, which hold its start while its end is lost.
 * - #VMNL_NET_ECONNREFUSED: an earlier datagram found no receiver, on a connected socket.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on POSIX.
 * - Any other translated system error.
 * \return Number of bytes of the datagram, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 * \attention \p views **MUST** hold at least one byte, as views of 0 bytes lose a datagram that holds bytes with #VMNL_NET_EMSGSIZE, and an empty one too on macOS.
 */
VMNL_NET_API size_t vmnl_net_socket_datagram_receive_from_views(VmnlNetSocketDatagram *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Destroys a datagram socket and closes its system socket.
 * \param netsock Socket to destroy, nullable.
 */
VMNL_NET_API void vmnl_net_socket_datagram_destroy(VmnlNetSocketDatagram *netsock);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_DATAGRAM_H */

/** @} */

/**
 * \example example_socket_datagram_basics.c
 * Creates two UDP sockets, sends a datagram from one to the other and receives it.
 */
