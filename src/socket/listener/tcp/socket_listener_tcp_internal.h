/**
 * \file socket_listener_tcp_internal.h
 * \brief Internal definition of the TCP listeners.
 *
 * A TCP listener wraps a system socket, so each of its operations calls the system socket wrapper.
 */

/**
 * \addtogroup SocketListener
 * @{
 */

#ifndef VMNL_NET_SOCKET_LISTENER_TCP_INTERNAL_H
#define VMNL_NET_SOCKET_LISTENER_TCP_INTERNAL_H

#include "socket/listener/socket_listener_internal.h"
#include "socket/stream/tcp/socket_stream_tcp_internal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief TCP listener, over a system socket.
 */
struct VmnlNetSocketListenerTcp {
    VmnlNetSocketListener base; /*!< Common part, first so that a VmnlNetSocketListener pointer converts to it. */
    struct VmnlNetSocketSystem socket; /*!< System socket, of type SOCK_STREAM. */
};

/**
 * \brief Creates a TCP listener.
 * \param ops Operations of TCP listeners, stored in the socket.
 * \param version IP version of the socket, #VMNL_NET_ADDRESS_IPV4 or #VMNL_NET_ADDRESS_IPV6.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOMEM: memory allocation failure.
 * - An error of vmnl_net_socket_system_open() or vmnl_net_socket_system_reuse_address().
 * \return Created socket on success, NULL otherwise.
 * \remark Opens an AF_INET socket for IPv4 and an AF_INET6 one for IPv6, calls vmnl_net_socket_system_reuse_address(), and frees the socket if one of them fails.
 */
VmnlNetSocketListener *vmnl_net_socket_listener_tcp_create(const struct VmnlNetSocketListenerOps *ops, VmnlNetAddressVersion version, VmnlNetError *error);

/**
 * \brief Gets the system socket of a TCP listener.
 * \param netsock Socket to read.
 * \return System socket.
 */
static inline VmnlNetHandle vmnl_net_socket_listener_tcp_handle(const VmnlNetSocketListener *netsock)
{
    return ((const struct VmnlNetSocketListenerTcp *) netsock)->socket.handle;
}

/**
 * \brief Gets the local address of a TCP listener, with vmnl_net_socket_system_local_address().
 * \param netsock Socket to read.
 * \param address Local address, unchanged on failure.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_local_address().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_listener_tcp_local_address(const VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return vmnl_net_socket_system_local_address(&((const struct VmnlNetSocketListenerTcp *) netsock)->socket, address, error);
}

/**
 * \brief Binds a TCP listener and makes it wait for connections, with vmnl_net_socket_system_bind() then vmnl_net_socket_system_listen().
 * \param netsock Socket to listen on.
 * \param address Local address.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_bind() or vmnl_net_socket_system_listen().
 * \return true on success, false otherwise.
 */
static inline bool vmnl_net_socket_listener_tcp_listen(VmnlNetSocketListener *netsock, const VmnlNetAddress *address, VmnlNetError *error)
{
    struct VmnlNetSocketSystem *listener = &((struct VmnlNetSocketListenerTcp *) netsock)->socket;

    return vmnl_net_socket_system_bind(listener, address, error) == true && vmnl_net_socket_system_listen(listener, error) == true;
}

/**
 * \brief Accepts a waiting connection as a TCP socket, with vmnl_net_socket_stream_tcp_accept().
 * \param netsock Listening socket.
 * \param address Address of the peer, NULL to skip it, unchanged on failure.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_stream_tcp_accept().
 * \return Accepted socket on success, NULL otherwise.
 */
static inline VmnlNetSocketStream *vmnl_net_socket_listener_tcp_accept(VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return vmnl_net_socket_stream_tcp_accept(&((struct VmnlNetSocketListenerTcp *) netsock)->socket, address, error);
}

/**
 * \brief Waits for a TCP listener, with vmnl_net_socket_system_wait_for().
 * \param netsock Socket to wait for.
 * \param events Events to wait for, known ones only.
 * \param timeout Nanoseconds to wait.
 * \param error Error code of the call, nullable, an error of vmnl_net_socket_system_wait_for().
 * \return Events of \p events that came, 0 on failure.
 */
static inline VmnlNetSocketEvents vmnl_net_socket_listener_tcp_wait_for(const VmnlNetSocketListener *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error)
{
    return vmnl_net_socket_system_wait_for(&((const struct VmnlNetSocketListenerTcp *) netsock)->socket, events, timeout, error);
}

/**
 * \brief Closes the system socket of a TCP listener and frees it.
 * \param netsock Socket to destroy.
 */
void vmnl_net_socket_listener_tcp_destroy(VmnlNetSocketListener *netsock);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_LISTENER_TCP_INTERNAL_H */

/** @} */
