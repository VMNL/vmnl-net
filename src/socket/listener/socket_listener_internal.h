/**
 * \file socket_listener_internal.h
 * \brief Internal definition of the listener sockets.
 *
 * Every type of listener starts with a VmnlNetSocketListener that points to its VmnlNetSocketListenerOps. A public function checks its arguments, then calls the operation of the type.
 */

/**
 * \addtogroup SocketListener
 * @{
 */

#ifndef VMNL_NET_SOCKET_LISTENER_INTERNAL_H
#define VMNL_NET_SOCKET_LISTENER_INTERNAL_H

#include <vmnl/net/socket/listener.h> /* IWYU pragma: export */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Operations of one type of listener.
 * \attention An operation **MUST** only be called after its public function checked the arguments, as it does not check them again.
 */
struct VmnlNetSocketListenerOps {
    VmnlNetSocketListener *(*create)(const struct VmnlNetSocketListenerOps *ops, VmnlNetAddressVersion version, VmnlNetError *error); /*!< Implements vmnl_net_socket_listener_create(), receiving this table as ops. */
    VmnlNetHandle (*handle)(const VmnlNetSocketListener *netsock); /*!< Implements vmnl_net_socket_listener_handle(). */
    bool (*local_address)(const VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error); /*!< Implements vmnl_net_socket_listener_local_address(). */
    bool (*listen)(VmnlNetSocketListener *netsock, const VmnlNetAddress *address, VmnlNetError *error); /*!< Implements vmnl_net_socket_listener_listen(). */
    VmnlNetSocketStream *(*accept)(VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error); /*!< Implements vmnl_net_socket_listener_accept(). */
    VmnlNetSocketEvents (*wait_for)(const VmnlNetSocketListener *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error); /*!< Implements vmnl_net_socket_listener_wait_for(), with known events only. */
    void (*destroy)(VmnlNetSocketListener *netsock); /*!< Implements vmnl_net_socket_listener_destroy(), freeing the socket. */
};

/**
 * \brief Common part of every listener.
 */
struct VmnlNetSocketListener {
    const struct VmnlNetSocketListenerOps *ops; /*!< Operations of the type of the socket. */
};

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_LISTENER_INTERNAL_H */

/** @} */
