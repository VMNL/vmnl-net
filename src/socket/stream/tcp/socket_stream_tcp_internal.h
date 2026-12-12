/**
 * \file socket_stream_tcp_internal.h
 * \brief Internal definition of the TCP sockets.
 *
 * A TCP socket wraps a system socket, so each of its operations calls the system socket wrapper.
 */

/**
 * \addtogroup SocketStream
 * @{
 */

#ifndef VMNL_NET_SOCKET_STREAM_TCP_INTERNAL_H
#define VMNL_NET_SOCKET_STREAM_TCP_INTERNAL_H

#include "socket/stream/socket_stream_internal.h"
#include "socket/system/socket_system_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief TCP socket, over a system socket.
 */
struct VmnlNetSocketStreamTcp {
    VmnlNetSocketStream base; /*!< Common part, first so that a VmnlNetSocketStream pointer converts to it. */
    struct VmnlNetSocketSystem socket; /*!< System socket, of type SOCK_STREAM. */
};

extern const struct VmnlNetSocketStreamOps vmnl_net_socket_stream_tcp_ops; /*!< Operations of TCP, which vmnl_net_socket_stream_tcp_accept() gives to an accepted socket. */

/**
 * \brief Creates a TCP socket.
 * \param ops Operations of TCP, stored in the socket.
 * \param version IP version of the socket, #VMNL_NET_ADDRESS_IPV4 or #VMNL_NET_ADDRESS_IPV6.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOMEM: memory allocation failure.
 * - An error of vmnl_net_socket_system_open().
 * \return Created socket on success, NULL otherwise.
 * \remark Opens an AF_INET socket for IPv4 and an AF_INET6 one for IPv6, and disables Nagle's algorithm with vmnl_net_socket_system_set_no_delay(), whose failure it ignores, as the option only changes the latency.
 */
VmnlNetSocketStream *vmnl_net_socket_stream_tcp_create(const struct VmnlNetSocketStreamOps *ops, VmnlNetAddressVersion version, VmnlNetError *error);

/**
 * \brief Accepts a connection waiting on a listening socket, as a TCP socket.
 * \param listener Listening system socket.
 * \param address Address of the peer, NULL to skip it, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOMEM: memory allocation failure, the connection staying in the queue.
 * - An error of vmnl_net_socket_system_accept().
 * \return Accepted socket on success, NULL otherwise.
 * \remark Allocates the socket before the accept, so a lack of memory never drops a connection.
 * \remark Disables Nagle's algorithm with vmnl_net_socket_system_set_no_delay(), and ignores its failure, as the next receive gives the error of the connection, like #VMNL_NET_ECONNRESET.
 */
VmnlNetSocketStream *vmnl_net_socket_stream_tcp_accept(struct VmnlNetSocketSystem *listener, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Gets the system socket of a TCP socket.
 * \param netsock Socket to read.
 * \return System socket.
 */
static inline VmnlNetHandle vmnl_net_socket_stream_tcp_handle(const VmnlNetSocketStream *netsock)
{
    return ((const struct VmnlNetSocketStreamTcp *) netsock)->socket.handle;
}

/**
 * \brief Gets the local address of a TCP socket, with vmnl_net_socket_system_local_address().
 * \param netsock Socket to read.
 * \param address Local address, unchanged on failure.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_local_address().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_local_address(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return vmnl_net_socket_system_local_address(&((const struct VmnlNetSocketStreamTcp *) netsock)->socket, address, error);
}

/**
 * \brief Gets the address of the peer of a TCP socket, with vmnl_net_socket_system_peer_address().
 * \param netsock Socket to read.
 * \param address Address of the peer, unchanged on failure.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_peer_address().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_peer_address(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return vmnl_net_socket_system_peer_address(&((const struct VmnlNetSocketStreamTcp *) netsock)->socket, address, error);
}

/**
 * \brief Sets TCP_NODELAY on a TCP socket, with vmnl_net_socket_system_set_no_delay().
 * \param netsock Socket to set.
 * \param enabled true to enable the option, false to disable it.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_set_no_delay().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_set_no_delay(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_no_delay(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, enabled, error);
}

/**
 * \brief Sets SO_KEEPALIVE on a TCP socket, with vmnl_net_socket_system_set_keep_alive().
 * \param netsock Socket to set.
 * \param enabled true to enable the option, false to disable it.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_set_keep_alive().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_set_keep_alive(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_keep_alive(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, enabled, error);
}

/**
 * \brief Sets the size of the system's receive buffer of a TCP socket, with vmnl_net_socket_system_set_receive_buffer_size().
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_set_receive_buffer_size().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_set_receive_buffer_size(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_receive_buffer_size(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, size, error);
}

/**
 * \brief Sets the size of the system's send buffer of a TCP socket, with vmnl_net_socket_system_set_send_buffer_size().
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_set_send_buffer_size().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_set_send_buffer_size(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_send_buffer_size(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, size, error);
}

/**
 * \brief Starts the connection of a TCP socket, with vmnl_net_socket_system_connect().
 * \param netsock Socket to connect.
 * \param address Remote address.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_connect().
 * \return true if the connection completed or started, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_connect(VmnlNetSocketStream *netsock, const VmnlNetAddress *address, VmnlNetError *error)
{
    return vmnl_net_socket_system_connect(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, address, error);
}

/**
 * \brief Waits until a TCP socket can receive or send, with vmnl_net_socket_system_wait_for(), or until its connection completes, with vmnl_net_socket_system_await_connection().
 * \param netsock Socket to wait for.
 * \param events Events to wait for, known ones only, or #VMNL_NET_SOCKET_STREAM_CONNECTED alone.
 * \param timeout Nanoseconds to wait.
 * \param error Error code of the call, nullable, an error of the function called.
 * \return Events of \p events that came, 0 on failure.
 */
VmnlNetSocketEvents vmnl_net_socket_stream_tcp_wait_for(VmnlNetSocketStream *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error);

/**
 * \brief Sends bytes on a TCP socket, with vmnl_net_socket_system_send_to().
 * \param netsock Socket to send on.
 * \param views Bytes to send, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_send_to().
 * \return Number of bytes sent, 0 on failure.
 */
static inline size_t vmnl_net_socket_stream_tcp_send(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error)
{
    return vmnl_net_socket_system_send_to(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, NULL, views, nviews, error);
}

/**
 * \brief Receives bytes from a TCP socket, with vmnl_net_socket_system_receive_from().
 * \param netsock Socket to receive from.
 * \param views Space to fill, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_receive_from().
 * \return Number of bytes received, 0 with #VMNL_NET_SUCCESS when the peer ended the stream, 0 on failure.
 */
static inline size_t vmnl_net_socket_stream_tcp_receive(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error)
{
    return vmnl_net_socket_system_receive_from(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, views, nviews, NULL, error);
}

/**
 * \brief Stops sending on a TCP socket, with vmnl_net_socket_system_shutdown().
 * \param netsock Socket to shut down.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_shutdown().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_stream_tcp_shutdown(VmnlNetSocketStream *netsock, VmnlNetError *error)
{
    return vmnl_net_socket_system_shutdown(&((struct VmnlNetSocketStreamTcp *) netsock)->socket, error);
}

/**
 * \brief Aborts the connection of a TCP socket with vmnl_net_socket_system_abort(), and frees the socket.
 * \param netsock Socket to abort.
 */
void vmnl_net_socket_stream_tcp_abort(VmnlNetSocketStream *netsock);

/**
 * \brief Closes the system socket of a TCP socket and frees it.
 * \param netsock Socket to destroy.
 */
void vmnl_net_socket_stream_tcp_destroy(VmnlNetSocketStream *netsock);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_STREAM_TCP_INTERNAL_H */

/** @} */
