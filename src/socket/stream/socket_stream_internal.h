/**
 * \file socket_stream_internal.h
 * \brief Internal definition of the stream sockets.
 *
 * Every type of stream socket starts with a VmnlNetSocketStream that points to its VmnlNetSocketStreamOps. A public function checks its arguments, then calls the operation of the type.
 */

/**
 * \addtogroup SocketStream
 * @{
 */

#ifndef VMNL_NET_SOCKET_STREAM_INTERNAL_H
#define VMNL_NET_SOCKET_STREAM_INTERNAL_H

#include <vmnl/net/socket/stream.h> /* IWYU pragma: export */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Operations of one type of stream socket.
 * \attention An operation **MUST** only be called after its public function checked the arguments, as it does not check them again.
 */
struct VmnlNetSocketStreamOps {
    VmnlNetSocketStream *(*create)(const struct VmnlNetSocketStreamOps *ops, VmnlNetAddressVersion version, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_create(), receiving this table as ops. */
    VmnlNetHandle (*handle)(const VmnlNetSocketStream *netsock); /*!< Implements vmnl_net_socket_stream_handle(). */
    bool (*local_address)(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_local_address(). */
    bool (*peer_address)(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_peer_address(). */
    bool (*set_no_delay)(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_set_no_delay(), NULL if the type does not group its writes. */
    bool (*set_keep_alive)(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_set_keep_alive(), NULL if the type has no keep-alive. */
    bool (*set_receive_buffer_size)(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_set_receive_buffer_size(), NULL if the type has no system buffer. */
    bool (*set_send_buffer_size)(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_set_send_buffer_size(), NULL if the type has no system buffer. */
    bool (*connect)(VmnlNetSocketStream *netsock, const VmnlNetAddress *address, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_connect(). */
    VmnlNetSocketEvents (*wait_for)(VmnlNetSocketStream *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_wait_for(), with known events only, or #VMNL_NET_SOCKET_STREAM_CONNECTED alone. */
    size_t (*send)(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_send_views(). */
    size_t (*receive)(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_receive_views(). */
    bool (*shutdown)(VmnlNetSocketStream *netsock, VmnlNetError *error); /*!< Implements vmnl_net_socket_stream_shutdown(). */
    void (*abort)(VmnlNetSocketStream *netsock); /*!< Implements vmnl_net_socket_stream_abort(), freeing the socket. */
    void (*destroy)(VmnlNetSocketStream *netsock); /*!< Implements vmnl_net_socket_stream_destroy(), freeing the socket. */
};

/**
 * \brief Common part of every stream socket.
 */
struct VmnlNetSocketStream {
    const struct VmnlNetSocketStreamOps *ops; /*!< Operations of the type of the socket. */
    size_t receive_limit; /*!< Most bytes that vmnl_net_socket_stream_receive() lets a buffer store, #VMNL_NET_SOCKET_RECEIVE_LIMIT at creation. */
};

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_STREAM_INTERNAL_H */

/** @} */
