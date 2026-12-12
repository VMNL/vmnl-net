/**
 * \file socket.h
 *
 * \defgroup Socket Socket
 * \addtogroup Socket
 * \brief Events and limits shared by the socket families.
 *
 * Events combine with `|`, like `VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE`, and a wait returns the ones that came.
 *
 * \par Calling without blocking
 * No socket function blocks. A call that would wait does nothing and fails at once with #VMNL_NET_EAGAIN, like a receive with no byte waiting or a send with a full send buffer.
 * 1. The call fails with #VMNL_NET_EAGAIN.
 * 2. The wait of the socket family, like vmnl_net_socket_stream_wait_for(), sleeps until the socket becomes readable or writable, or until its timeout passes.
 * 3. The call is made again. It may still fail with #VMNL_NET_EAGAIN, as Linux may report a socket readable for bytes that it then drops, like bytes with a wrong checksum, so the loop waits again.
 * .
 * \snippet{trimleft} example_socket_stream_basics.c retry_send
 *
 * \par Waiting for several sockets
 * A wait covers one socket until the polling of version 0.6.
 * Until then, an application with several sockets checks each one in turn with a timeout of 0, which keeps the processor busy unless it sleeps between turns, or passes their handles, like the one of vmnl_net_socket_stream_handle(), to poll() or WSAPoll() itself.
 * @{
 */

#ifndef VMNL_NET_SOCKET_H
#define VMNL_NET_SOCKET_H

#include <stdint.h>

#define VMNL_NET_SOCKET_MAX_VIEWS          1024 /*!< Most views that a send or a receive takes, the IOV_MAX of Linux and macOS, on every system. */
#define VMNL_NET_SOCKET_RECEIVE_ALLOCATION 65536 /*!< Free bytes that a receive asks of a full dynamic or chunked buffer, within the receive limit of the socket. */
#define VMNL_NET_SOCKET_RECEIVE_LIMIT      1048576 /*!< Receive limit of a socket at its creation, the most bytes that a receive into a buffer lets it store. */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Events of a socket, a combination of #VMNL_NET_SOCKET_READABLE and #VMNL_NET_SOCKET_WRITABLE.
 */
typedef uint32_t VmnlNetSocketEvents;

#define VMNL_NET_SOCKET_READABLE UINT32_C(1) /*!< A receive, or an accept on a listener, has something waiting, or an error to give. */
#define VMNL_NET_SOCKET_WRITABLE UINT32_C(2) /*!< A send has room in the system's send buffer, or an error to give. */

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_H */

/** @} */
