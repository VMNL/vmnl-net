/**
 * \file listener.h
 *
 * \defgroup SocketListener Listener socket
 * \addtogroup SocketListener
 * \brief Sockets that wait for connections and accept each one as a stream socket, behind one API for every type, like TCP.
 *
 * A listener is created with a type, like #VMNL_NET_SOCKET_LISTENER_TCP, listens on a local address, then accepts each connection as a VmnlNetSocketStream of the matching type.
 * A listener never blocks, so an accept without a waiting connection fails with #VMNL_NET_EAGAIN, and vmnl_net_socket_listener_wait_for() tells when one waits.
 * A listener can bind again at once to a port whose connections wait in TIME_WAIT.
 * No other listener can take its address and port, except on macOS in the cases that vmnl_net_socket_listener_listen() lists.
 * An IPv6 listener also accepts IPv4 peers, through their address mapped as ::ffff:a.b.c.d.
 *
 * \par Creating a context
 * \attention A context **MUST** exist while a listener is open, as the contexts start the sockets of Windows.
 * \snippet{trimleft} example_socket_stream_basics.c create_context
 *
 * \par Listening with TCP
 * The IP version of the listener comes from its address, with vmnl_net_address_version().
 * \snippet{trimleft} example_socket_stream_basics.c listen
 *
 * \par Accepting a connection
 * \snippet{trimleft} example_socket_stream_basics.c accept
 *
 * \par Destroying a listener
 * \snippet{trimleft} example_socket_stream_basics.c destroy_socket
 *
 * \see \ref example_socket_stream_basics.c
 * @{
 */

#ifndef VMNL_NET_SOCKET_LISTENER_H
#define VMNL_NET_SOCKET_LISTENER_H

#include <vmnl/net/socket/stream.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Opaque listener socket.
 * \attention A socket **MUST** be used by one thread at a time, as it has no lock.
 */
typedef struct VmnlNetSocketListener VmnlNetSocketListener;

/**
 * \brief Type of a listener socket.
 */
typedef uint32_t VmnlNetSocketListenerType;

#define VMNL_NET_SOCKET_LISTENER_TCP UINT32_C(1) /*!< TCP over IPv4 or IPv6, which accepts #VMNL_NET_SOCKET_STREAM_TCP sockets. */

/**
 * \brief Creates a listener socket.
 * \param type Type of the socket, like #VMNL_NET_SOCKET_LISTENER_TCP.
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
 * \remark The socket must be destroyed with vmnl_net_socket_listener_destroy().
 * \remark A program that the process starts does not inherit the socket, except one that another thread starts during the creation, on macOS.
 */
VMNL_NET_API VMNL_NET_NODISCARD VmnlNetSocketListener *vmnl_net_socket_listener_create(VmnlNetSocketListenerType type, VmnlNetAddressVersion version, VmnlNetError *error);

/**
 * \brief Gets the native handle of a listener, to watch it with the system's own calls.
 * \param netsock Socket to read.
 * \return Native handle, a SOCKET on Windows and a file descriptor elsewhere.
 * \attention
 * - The handle **MUST** not be closed, as the socket owns it.
 * - The socket **MUST** only bind and listen through vmnl_net_socket_listener_listen(), and **MUST** never connect.
 * - The handle **MUST** stay non-blocking, as no function of the socket blocks.
 */
VMNL_NET_API VmnlNetHandle vmnl_net_socket_listener_handle(const VmnlNetSocketListener *netsock);

/**
 * \brief Gets the local address of a listener.
 * \param netsock Socket to read.
 * \param address Local address, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p netsock is not listening yet, on Windows.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Gives the port the system chose after a listen on #VMNL_NET_ADDRESS_ANY_PORT. Before it, Linux and macOS give the wildcard address of the socket's version with port 0, while Windows refuses the call.
 */
VMNL_NET_API bool vmnl_net_socket_listener_local_address(const VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Binds a listener to a local address and makes it wait for connections.
 * \param netsock Socket to listen on.
 * \param address Local address, with #VMNL_NET_ADDRESS_ANY_PORT to let the system choose the port.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is an IPv6 address and \p netsock an IPv4 socket.
 * - #VMNL_NET_EADDRINUSE: another socket listens on \p address or on an address of the same port that overlaps it, like the wildcard, or no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT on Linux.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address does not belong to the host, or no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT on macOS.
 * - #VMNL_NET_EACCES: the port needs privileges, like a port below 1024 on Linux, or on an address other than the wildcard on macOS, the process lacks privileges on macOS, or, on Windows, a listener on the wildcard holds the port and \p address is a specific address of its version, or the IPv4 wildcard while that listener is an IPv6 one.
 * - #VMNL_NET_EINVAL: \p netsock already listens, or an earlier listen bound it and then failed.
 * - #VMNL_NET_ENOBUFS: no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT, on Windows.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Binds and listens in one call, so a listener always has the address it was given, as POSIX would bind an unbound one to a port of its choice and Windows would refuse it.
 * \remark macOS lets a specific address and the wildcard of the same version listen on one port, in either order, and an IPv6 listener on the wildcard listen on the port of an IPv4 listener on the wildcard.
 * \remark Asks the system for a queue of SOMAXCONN waiting connections, which it may shorten to its own limit.
 */
VMNL_NET_API bool vmnl_net_socket_listener_listen(VmnlNetSocketListener *netsock, const VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Accepts a waiting connection as a stream socket.
 * \param netsock Listening socket.
 * \param address Address of the peer, NULL to skip it, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAGAIN: no connection is waiting.
 * - #VMNL_NET_EINVAL: \p netsock is not listening.
 * - #VMNL_NET_ENOMEM: memory allocation failure, the connection staying in the queue, or the system lacks memory.
 * - #VMNL_NET_ECONNABORTED: a waiting connection was aborted, on POSIX.
 * - #VMNL_NET_ECONNRESET: the peer closed a waiting connection, on Windows.
 * - #VMNL_NET_EMFILE: no descriptor is left for the process, the connection staying in the queue on Linux, while macOS closes it, so the client receives the end of the stream.
 * - #VMNL_NET_ENFILE: no file is left for the system, on POSIX.
 * - #VMNL_NET_ENOBUFS: the system lacks memory.
 * - #VMNL_NET_EPERM: a firewall rule forbids the connection, on Linux.
 * - #VMNL_NET_ENETDOWN, #VMNL_NET_ENETUNREACH, #VMNL_NET_EHOSTUNREACH, #VMNL_NET_ENOTSUP or #VMNL_NET_FSYSTEM: a network error was pending on the new connection, on Linux, which advises a retry like #VMNL_NET_EAGAIN.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return Accepted socket on success, NULL otherwise.
 * \remark The accepted socket has the stream type that matches the listener, and must be destroyed with vmnl_net_socket_stream_destroy().
 * \remark A program that the process starts does not inherit the accepted socket, except one that another thread starts during the accept, on macOS.
 */
VMNL_NET_API VMNL_NET_NODISCARD VmnlNetSocketStream *vmnl_net_socket_listener_accept(VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Waits until a listener has a connection waiting.
 * \param netsock Socket to wait for.
 * \param events Events to wait for, #VMNL_NET_SOCKET_READABLE for a waiting connection.
 * \param timeout Nanoseconds to wait, 0 to check without waiting, #VMNL_NET_CLOCK_INF to wait without limit.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p events is 0, or holds another event than #VMNL_NET_SOCKET_READABLE, as a listener never becomes writable.
 * - #VMNL_NET_ETIMEDOUT: none of \p events came within \p timeout.
 * - #VMNL_NET_ENOMEM, #VMNL_NET_ENOBUFS, or #VMNL_NET_EAGAIN on macOS: the system lacks memory.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return Events of \p events that came, 0 on failure.
 */
VMNL_NET_API VmnlNetSocketEvents vmnl_net_socket_listener_wait_for(const VmnlNetSocketListener *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error);

/**
 * \brief Destroys a listener and closes its system socket, the waiting connections included.
 * \param netsock Socket to destroy, nullable.
 */
VMNL_NET_API void vmnl_net_socket_listener_destroy(VmnlNetSocketListener *netsock);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_LISTENER_H */

/** @} */
