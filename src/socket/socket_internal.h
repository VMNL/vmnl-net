/**
 * \file socket_internal.h
 * \brief Helpers shared by the socket families.
 */

/**
 * \addtogroup Socket
 * @{
 */

#ifndef VMNL_NET_SOCKET_INTERNAL_H
#define VMNL_NET_SOCKET_INTERNAL_H

#include <vmnl/net/buffer.h>
#include <vmnl/net/socket.h> /* IWYU pragma: export */

#define VMNL_NET_SOCKET_ANY_SPACE 1 /*!< Free bytes to ask for when any free space will do, so that vmnl_net_buffer_prepare() gives the free space a buffer already has, and grows it only when it has none. */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Prepares the free space of a buffer for a receive, cut so that the buffer stores at most \p limit bytes after it.
 * \param buffer Buffer to receive into.
 * \param nrequested Free bytes to ask vmnl_net_buffer_prepare() for, more than 0, cut to the bytes that \p limit allows. #VMNL_NET_SOCKET_ANY_SPACE asks for the free space that \p buffer already has.
 * \param nrequired Bytes that \p limit must allow, more than 0.
 * \param limit Most bytes that \p buffer stores after the receive.
 * \param views Free space that vmnl_net_buffer_prepare() gives, cut to the bytes that \p limit allows, in order.
 * \param nviews Number of elements of \p views on input, number of views filled on output.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOBUFS: \p limit allows fewer than \p nrequired bytes, or \p buffer is flat or ring and lacks the free space.
 * - Any other error of vmnl_net_buffer_prepare().
 * \return true on success, false otherwise.
 */
bool vmnl_net_socket_prepare(VmnlNetBuffer *buffer, size_t nrequested, size_t nrequired, size_t limit, VmnlNetBufferView *views, size_t *nviews, VmnlNetError *error);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_INTERNAL_H */

/** @} */
