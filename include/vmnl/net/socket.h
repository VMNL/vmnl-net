/**
 * \file socket.h
 *
 * \defgroup Socket Socket
 * \addtogroup Socket
 * \brief Starting point of the sockets, with the events and limits shared by their families.
 *
 * Events combine with `|`, like `VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE`, and a wait returns the ones that came.
 *
 * The [getting started](https://vmnl.github.io/vmnl-net/getting_started.html) guide follows the life of a socket, from the context to the destroy, through the examples.
 *
 * \par Calling without blocking
 * No socket function blocks except the waits.
 * A call that would wait does nothing and fails at once with #VMNL_NET_EAGAIN, like a receive with no byte waiting or a send with a full send buffer.
 * 1. The call fails with #VMNL_NET_EAGAIN.
 * 2. The wait of the socket family, like vmnl_net_socket_stream_wait_for(), sleeps until the socket becomes readable or writable, or until its timeout passes.
 * 3. The call is made again. It may still fail with #VMNL_NET_EAGAIN, as Linux may report a socket readable for bytes that it then drops, like bytes with a wrong checksum, so the loop waits again.
 * .
 * \snippet{trimleft} example_socket_stream_basics.c retry_send
 *
 * \par Waiting
 * Every wait rounds its timeout up to whole milliseconds, so it never ends early, and a timeout of a few microseconds waits at least 1 millisecond.
 * A signal handled by the application does not end a wait, which goes on for the time left.
 * A wait whose timeout passes fails with #VMNL_NET_ETIMEDOUT, except the wait for a stream connection, which fails with #VMNL_NET_EAGAIN, as #VMNL_NET_ETIMEDOUT there means that the system gave up on the connection.
 *
 * \par Waiting for several sockets
 * A wait covers one socket.
 * An application with several sockets passes their handles, like the one that vmnl_net_socket_stream_handle() gives, to poll() or WSAPoll() itself.
 * Checking each socket in turn with a timeout of 0 keeps the processor busy, unless the application sleeps between turns.
 * A stream socket that connects still goes through vmnl_net_socket_stream_wait_for() with #VMNL_NET_SOCKET_STREAM_CONNECTED once its handle is writable, as vmnl_net_socket_stream_connect() requires, until the wait on several sockets of 0.6.0 marks it connected itself.
 *
 * \par Differences between systems
 * The socket families share these differences, and each family lists its own.
 * \if MAN
 * The HTML documentation lists them in a table.
 * \else
 * | Case | Linux | macOS | Windows |
 * |------|-------|-------|---------|
 * | A program that the process starts | Does not inherit the socket | Inherits it only when another thread starts it during the creation or the accept | Does not inherit the socket |
 * | The local address before the socket has a port | The wildcard of the socket's version, with port 0 | The wildcard of the socket's version, with port 0 | Fails |
 * | The size of a system buffer, read with getsockopt() on the handle | Twice the size set, for the system's bookkeeping, up to twice net.core.rmem_max or net.core.wmem_max | The size set, up to kern.ipc.maxsockbuf | The size set |
 * \endif
 * @{
 */

#ifndef VMNL_NET_SOCKET_H
#define VMNL_NET_SOCKET_H

#include <stdint.h>

#define VMNL_NET_SOCKET_MAX_VIEWS          1024 /*!< Most views that a send or a receive takes, the IOV_MAX of Linux and macOS, on every system. */
#define VMNL_NET_SOCKET_RECEIVE_ALLOCATION 65536 /*!< Free bytes that a stream receive asks of a full dynamic or chunked buffer, within the receive limit of the socket. */
#define VMNL_NET_SOCKET_RECEIVE_LIMIT      1048576 /*!< Receive limit of a socket at its creation, the most bytes that a receive into a buffer lets it store. */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Events of a socket, a combination of #VMNL_NET_SOCKET_READABLE and #VMNL_NET_SOCKET_WRITABLE, or #VMNL_NET_SOCKET_STREAM_CONNECTED for a stream socket.
 */
typedef uint32_t VmnlNetSocketEvents;

#define VMNL_NET_SOCKET_READABLE UINT32_C(1) /*!< A receive, or an accept on a listener, has something waiting, or an error to give. */
#define VMNL_NET_SOCKET_WRITABLE UINT32_C(2) /*!< A send has room in the system's send buffer, or an error to give. */

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_H */

/** @} */
