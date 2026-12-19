/**
 * \file stream.h
 *
 * \defgroup SocketStream Stream socket
 * \addtogroup SocketStream
 * \brief Sockets that send and receive a stream of bytes over a connection, behind one API for every type, like TCP.
 *
 * A stream socket is created with a type, like #VMNL_NET_SOCKET_STREAM_TCP, and every function then works the same whatever the type.
 * A stream socket connects to one peer, or comes from vmnl_net_socket_listener_accept().
 * A stream socket never blocks, so a call that would wait fails with #VMNL_NET_EAGAIN.
 * A connection can complete after vmnl_net_socket_stream_connect() returns, and vmnl_net_socket_stream_wait_for() with #VMNL_NET_SOCKET_STREAM_CONNECTED waits for it and gives its result, or #VMNL_NET_EAGAIN while it is in progress.
 * #VMNL_NET_SOCKET_WRITABLE does not tell that the connection completed.
 * After a failed connection, the calls give the answer of the system, which differs from one system to another, so the socket is destroyed and a new one connects.
 * The bytes arrive in order, once each, but a send may take only part of them, and a receive may get the bytes of several sends, or part of one.
 * An IPv6 socket also reaches IPv4 peers, through their address mapped as ::ffff:a.b.c.d.
 *
 * \attention A context **MUST** exist while a stream socket is open, as a context starts Winsock, the sockets of Windows.
 *
 * \par Choosing a send and a receive
 * - The buffer functions send the stored bytes of a buffer and drop the ones sent, so the rest waits for the next send, and receive after the stored bytes, which suits most programs.
 * - The views functions send and receive through views of any memory, like an array of the application.
 *   The application then moves its views past the bytes sent or received.
 * .
 *
 * \par Types
 * The type is picked at creation, and an option that a type lacks fails with #VMNL_NET_ENOTSUP.
 *
 * \if MAN
 * The HTML documentation compares the types in a table.
 * \else
 * |                     | TCP          |
 * |---------------------|--------------|
 * | Network             | IPv4 or IPv6 |
 * | No delay            | Yes          |
 * | Keep-alive          | Yes          |
 * | System buffers      | Yes          |
 * \endif
 *
 * \par Connecting a TCP socket
 * The IP version of the socket comes from the remote address, with vmnl_net_address_version(), here the address of a listener.
 * \snippet{trimleft} example_socket_stream_basics.c connect
 *
 * \par Sending bytes
 * \snippet{trimleft} example_socket_stream_basics.c send_bytes
 *
 * \par Receiving bytes
 * \snippet{trimleft} example_socket_stream_basics.c receive_bytes
 *
 * \par Echoing through a buffer
 * The receive and the send take the buffer itself, and the bytes need no intermediate copy, see \ref Buffer.
 * \snippet{trimleft} example_socket_stream_echo.c echo_bytes
 *
 * \par Closing a connection
 * vmnl_net_socket_stream_shutdown() ends the sending side, so the peer receives the bytes sent, then the end of the stream, while the socket still receives.
 * vmnl_net_socket_stream_destroy() lets the system send the unsent bytes, then ends the stream, and vmnl_net_socket_stream_abort() drops them and resets the connection.
 *
 * \see \ref example_socket_stream_basics.c, \ref example_socket_stream_echo.c, \ref example_socket_stream_client.c
 *
 * \par Differences between systems
 * The \ref Socket page lists the differences that the families share.
 * \if MAN
 * The HTML documentation lists them in a table.
 * \else
 * | Case | Linux | macOS | Windows |
 * |------|-------|-------|---------|
 * | The peer's address while the connection is in progress | Fails with #VMNL_NET_ENOTCONN | Fails with #VMNL_NET_ENOTCONN | Given |
 * | A connection to a closed port of the host itself | Refused at once, or connected to itself when the system picks this port for the socket | Refused at once | Refused after about 2 seconds, as Windows sends the request again, or connected to itself when the system picks this port for the socket |
 * | A connection to a wildcard address | Reaches the host itself | Reaches the host itself | Fails with #VMNL_NET_EADDRNOTAVAIL, which the wait for #VMNL_NET_SOCKET_STREAM_CONNECTED gives at times as #VMNL_NET_ENOTCONN |
 * | A connect after a failed connection | Gives the failed connection's error while no call gave it yet, fails once more, then starts a new connection | Fails, with an error that changes with the version | Starts a new connection |
 * | A wait for #VMNL_NET_SOCKET_STREAM_CONNECTED after the peer reset the completed connection | Fails with #VMNL_NET_ECONNRESET | Fails with #VMNL_NET_ECONNRESET | Gives #VMNL_NET_SOCKET_STREAM_CONNECTED, then the reset at the next call |
 * | A wait for #VMNL_NET_SOCKET_READABLE or #VMNL_NET_SOCKET_WRITABLE on a socket never connected | Ready at once | Waits the whole timeout | Waits the whole timeout |
 * | A receive after a failed connection or a reset, once its error was given | 0 bytes with #VMNL_NET_SUCCESS, like an end of stream | 0 bytes with #VMNL_NET_SUCCESS, like an end of stream | The error, at each call |
 * \endif
 * @{
 */

#ifndef VMNL_NET_SOCKET_STREAM_H
#define VMNL_NET_SOCKET_STREAM_H

#include <vmnl/net/address.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/handle.h>
#include <vmnl/net/socket.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Opaque stream socket.
 * \attention A socket **MUST** be used by one thread at a time, as it has no lock.
 */
typedef struct VmnlNetSocketStream VmnlNetSocketStream;

/**
 * \brief Type of a stream socket, see the types of the \ref SocketStream module.
 */
typedef uint32_t VmnlNetSocketStreamType;

#define VMNL_NET_SOCKET_STREAM_TCP UINT32_C(1) /*!< TCP over IPv4 or IPv6. */

#define VMNL_NET_SOCKET_STREAM_CONNECTED UINT32_C(4) /*!< The connection completed, an event that vmnl_net_socket_stream_wait_for() takes alone. */

/**
 * \brief Creates a stream socket.
 * \param type Type of the socket, like #VMNL_NET_SOCKET_STREAM_TCP.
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
VMNL_NET_API VMNL_NET_NODISCARD VmnlNetSocketStream *vmnl_net_socket_stream_create(VmnlNetSocketStreamType type, VmnlNetAddressVersion version, VmnlNetError *error);

/**
 * \brief Gets the native handle of a stream socket, to watch it with the system's own calls.
 * \param netsock Socket to read.
 * \return Native handle, a SOCKET on Windows and a file descriptor elsewhere.
 * \attention
 * - The handle **MUST** not be closed, as the socket owns it.
 * - The socket **MUST** only connect through vmnl_net_socket_stream_connect(), as the library keeps its connection to answer the same on every system.
 * - The socket **MUST** never listen.
 * - The handle **MUST** stay non-blocking and without SO_LINGER, as no function of the socket blocks.
 */
VMNL_NET_API VmnlNetHandle vmnl_net_socket_stream_handle(const VmnlNetSocketStream *netsock);

/**
 * \brief Gets the local address of a stream socket.
 * \param netsock Socket to read.
 * \param address Local address, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p netsock has no port yet, before vmnl_net_socket_stream_connect(), on Windows.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Gives the port the system chose at the connection.
 */
VMNL_NET_API bool vmnl_net_socket_stream_local_address(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Gets the address of the peer of a connected stream socket.
 * \param netsock Socket to read.
 * \param address Address of the peer, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock is not connected, or its connection has not completed yet on POSIX.
 * - #VMNL_NET_EINVAL: the connection of \p netsock failed, on macOS.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_peer_address(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Sends the small writes of a stream socket at once, instead of grouping them.
 *
 * A TCP socket sends its writes at once from its creation or its accept, unless the system refuses the option, so false brings Nagle's algorithm back.
 * \param netsock Socket to set.
 * \param enabled true to send at once, false to let the system group the writes with Nagle's algorithm.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock does not group its writes.
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_set_no_delay(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error);

/**
 * \brief Sends probes on an idle stream socket, to detect a peer that disappeared.
 * \param netsock Socket to set.
 * \param enabled true to send the probes, with the system's delays, false to stop them.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock has no keep-alive.
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_set_keep_alive(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error);

/**
 * \brief Sets the size of the receive buffer that the system keeps for a stream socket.
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock has no system buffer.
 * - #VMNL_NET_EINVAL: \p size is 0 or greater than INT_MAX.
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_set_receive_buffer_size(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Sets the size of the send buffer that the system keeps for a stream socket.
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTSUP: the type of \p netsock has no system buffer.
 * - #VMNL_NET_EINVAL: \p size is 0 or greater than INT_MAX.
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_set_send_buffer_size(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Sets the receive limit of a stream socket, the most bytes that vmnl_net_socket_stream_receive() lets a buffer store.
 *
 * The limit keeps a peer from taking the memory of the host through a dynamic or chunked buffer.
 * It is #VMNL_NET_SOCKET_RECEIVE_LIMIT on a created or accepted socket.
 * A socket at its limit stays readable, and each receive gives #VMNL_NET_ENOBUFS until the application consumes bytes of the buffer.
 * vmnl_net_socket_stream_receive_views() ignores the limit.
 * \param netsock Socket to set.
 * \param size Most bytes that a buffer stores after a receive.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p size is 0.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_set_receive_limit(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Starts a connection to a remote address.
 *
 * The connection completes later, and vmnl_net_socket_stream_wait_for() with #VMNL_NET_SOCKET_STREAM_CONNECTED waits for it and gives its result.
 * Until then, a send or a receive fails with #VMNL_NET_EAGAIN.
 * \param netsock Socket to connect.
 * \param address Remote address.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is an IPv6 address and \p netsock an IPv4 socket.
 * - #VMNL_NET_EADDRNOTAVAIL: no ephemeral port is left on Linux, or the port of \p address is 0 on macOS and Windows.
 * - #VMNL_NET_EALREADY: a previous connection has not completed yet.
 * - #VMNL_NET_EISCONN: \p netsock is already connected.
 * - #VMNL_NET_ECONNABORTED: a previous connection of \p netsock failed and a call gave its error, once on Linux.
 * - #VMNL_NET_ECONNREFUSED: no socket listens at \p address, or a previous connection of \p netsock was refused and no call gave its error yet, on Linux.
 * - #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH: no route reaches \p address.
 * - #VMNL_NET_ETIMEDOUT: the connection timed out.
 * - #VMNL_NET_EACCES or #VMNL_NET_EPERM: a firewall or a security rule forbids the connection, on Linux.
 * - #VMNL_NET_ENOBUFS: the system lacks buffers, on macOS and Windows.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - Any other translated system error.
 * \return true if the connection started, false otherwise.
 * \remark The system decides when a connection times out, after about 127 seconds on Linux, 75 on macOS and 21 on Windows, so a client that needs a shorter limit bounds its wait with vmnl_net_socket_stream_wait_for().
 * \remark A connection to a closed port of the host itself can connect the socket to itself, when the system picks this same port for the socket, as TCP lets two sockets open a connection to each other. A listening port outside the range of ports that the system picks avoids it.
 * \remark A new connection on a socket accepted, or seen connected by vmnl_net_socket_stream_connect() or vmnl_net_socket_stream_wait_for(), fails with #VMNL_NET_EISCONN on every system, even once the peer reset the connection.
 * \attention A started connection **MUST** go through vmnl_net_socket_stream_wait_for() with #VMNL_NET_SOCKET_STREAM_CONNECTED until it succeeds, even once the handle of the socket is writable, as the library only marks the socket connected there, and vmnl_net_socket_stream_shutdown() fails with #VMNL_NET_ENOTCONN until then.
 */
VMNL_NET_API bool vmnl_net_socket_stream_connect(VmnlNetSocketStream *netsock, const VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Waits until a stream socket can receive or send, or until its connection completes.
 *
 * Bytes waiting or the end of the stream make the socket readable, and room in the system's send buffer makes it writable.
 * An error waiting for the next call makes the socket ready for every event asked.
 * #VMNL_NET_SOCKET_STREAM_CONNECTED waits until the connection completes, and gives its result.
 * It succeeds at once on a socket already seen connected, like an accepted one, and fails at once on a socket never connected.
 * \param netsock Socket to wait for.
 * \param events Events to wait for, #VMNL_NET_SOCKET_READABLE, #VMNL_NET_SOCKET_WRITABLE or both, or #VMNL_NET_SOCKET_STREAM_CONNECTED alone.
 * \param timeout Nanoseconds to wait, 0 to check without waiting, #VMNL_NET_CLOCK_INF to wait without limit.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ETIMEDOUT: none of \p events came within \p timeout, or the system gave up on the connection for #VMNL_NET_SOCKET_STREAM_CONNECTED.
 * - #VMNL_NET_EAGAIN: the connection did not complete within \p timeout, for #VMNL_NET_SOCKET_STREAM_CONNECTED, so a later wait may still see it complete.
 * - The error of a failed connection, like #VMNL_NET_ECONNREFUSED, #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH, for #VMNL_NET_SOCKET_STREAM_CONNECTED, once on POSIX and at each call on Windows.
 * - #VMNL_NET_ENOTCONN: \p events is #VMNL_NET_SOCKET_STREAM_CONNECTED and \p netsock was never connected, its failed connection was already given on POSIX, or at times its connection to a wildcard address failed on Windows.
 * - #VMNL_NET_EINVAL: \p events is 0, holds an unknown event, or holds #VMNL_NET_SOCKET_STREAM_CONNECTED with another event.
 * - #VMNL_NET_ENOMEM, #VMNL_NET_ENOBUFS, or #VMNL_NET_EAGAIN on macOS: the system lacks memory.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return Events of \p events that came, 0 on failure.
 * \remark #VMNL_NET_SOCKET_STREAM_CONNECTED waits for room in the send buffer on a connected socket that filled it before any wait for the connection, and gives #VMNL_NET_EAGAIN until then.
 * \remark The library needs Windows 10 version 2004 or later, as #VMNL_NET_SOCKET_STREAM_CONNECTED relies on WSAPoll(), which reports a failed connection only since this version.
 */
VMNL_NET_API VmnlNetSocketEvents vmnl_net_socket_stream_wait_for(VmnlNetSocketStream *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error);

/**
 * \brief Sends the stored bytes of a buffer on a connected stream socket.
 *
 * The send starts at the first stored byte, and drops the bytes sent from the buffer.
 * The bytes left stay in the buffer, and #VMNL_NET_SOCKET_WRITABLE tells when the system has room for them.
 * A chunked buffer sends at most #VMNL_NET_SOCKET_MAX_VIEWS chunks per call.
 * \param netsock Socket to send on.
 * \param buffer Buffer to send from.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p buffer is empty.
 * - Any error of vmnl_net_socket_stream_send_views().
 * \return Number of bytes sent and dropped from \p buffer, which can be less than it stores, 0 on failure.
 */
VMNL_NET_API size_t vmnl_net_socket_stream_send(VmnlNetSocketStream *netsock, VmnlNetBuffer *buffer, VmnlNetError *error);

/**
 * \brief Sends the bytes of views on a connected stream socket.
 * \param netsock Socket to send on.
 * \param views Bytes to send, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAGAIN: the system's send buffer is full, or the connection has not completed yet.
 * - #VMNL_NET_EPIPE: vmnl_net_socket_stream_shutdown() stopped sending, \p netsock was never connected on Linux, its connection failed on POSIX, or the peer reset the connection on macOS and on Linux once a call gave #VMNL_NET_ECONNRESET.
 * - #VMNL_NET_ENOTCONN: \p netsock was never connected on macOS and Windows, or keep-alive dropped the connection earlier on Windows.
 * - #VMNL_NET_ECONNREFUSED: the connection failed, once on Linux while no call gave its error yet, and at each call on Windows.
 * - #VMNL_NET_ECONNRESET: the peer reset the connection, once on Linux, and at each call on Windows.
 * - #VMNL_NET_ETIMEDOUT: the peer stopped acknowledging the data, on Linux.
 * - #VMNL_NET_ECONNABORTED: the connection failed, like on a timeout, on Windows.
 * - #VMNL_NET_ENETRESET: keep-alive detected a failure, on Windows.
 * - #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH: no route reaches the peer, on macOS.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - #VMNL_NET_EADDRNOTAVAIL: the local address is no longer available on macOS, or the connection to a wildcard address failed on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS.
 * - Any other translated system error.
 * \return Number of bytes sent, which can be less than \p views hold, 0 on failure.
 * \remark Never raises SIGPIPE.
 * \remark Passes \p views to the system without reading them, so views of more than INT_MAX bytes in all get the answer of the system.
 */
VMNL_NET_API size_t vmnl_net_socket_stream_send_views(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error);

/**
 * \brief Receives bytes from a connected stream socket into a buffer.
 *
 * The receive fills the free space that vmnl_net_buffer_prepare() gives, until \p buffer stores the receive limit of \p netsock, see vmnl_net_socket_stream_set_receive_limit().
 * A dynamic or chunked buffer whose size equals its capacity first grows to give #VMNL_NET_SOCKET_RECEIVE_ALLOCATION free bytes, or the bytes that the limit leaves when fewer.
 * \param netsock Socket to receive from.
 * \param buffer Buffer that stores the bytes received after its stored bytes.
 * \param error Error code of the call, nullable, but needed to tell the end of the stream from a failure:
 * - #VMNL_NET_ENOBUFS: \p buffer stores as many bytes as the receive limit of \p netsock or more, or is a full flat or ring buffer.
 * - #VMNL_NET_ENOMEM: \p buffer could not grow.
 * - Any error of vmnl_net_socket_stream_receive_views().
 * \return Number of bytes received and stored in \p buffer, 0 with #VMNL_NET_SUCCESS when the peer ended the stream, or on POSIX after a failed connection or a reset once its error was given, 0 on failure.
 * \remark The system also gives #VMNL_NET_ENOBUFS when it lacks memory on POSIX, so a full buffer is told apart with vmnl_net_buffer_size(), vmnl_net_buffer_capacity() and the receive limit.
 */
VMNL_NET_API size_t vmnl_net_socket_stream_receive(VmnlNetSocketStream *netsock, VmnlNetBuffer *buffer, VmnlNetError *error);

/**
 * \brief Receives bytes from a connected stream socket into views.
 * \param netsock Socket to receive from.
 * \param views Space to fill, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable, but needed to tell the end of the stream from a failure:
 * - #VMNL_NET_EAGAIN: no byte is waiting, or the connection has not completed yet.
 * - #VMNL_NET_ENOTCONN: \p netsock was never connected on POSIX, or keep-alive dropped the connection earlier on Windows.
 * - #VMNL_NET_ECONNREFUSED: the connection failed, once on POSIX while no call gave its error yet, and at each call on Windows.
 * - #VMNL_NET_EADDRNOTAVAIL: the connection to a wildcard address failed, at each call on Windows.
 * - #VMNL_NET_ECONNRESET: the peer reset the connection, once on POSIX, and at each call on Windows.
 * - #VMNL_NET_ETIMEDOUT: the connection timed out.
 * - #VMNL_NET_ECONNABORTED: the connection failed, like on a timeout, on Windows.
 * - #VMNL_NET_ENETRESET: keep-alive detected a failure, on Windows.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on POSIX.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS, or \p netsock was never connected on Windows.
 * - Any other translated system error.
 * \return Number of bytes received, 0 with #VMNL_NET_SUCCESS when the peer ended the stream, or on POSIX after a failed connection or a reset once its error was given, 0 on failure.
 * \attention \p views **MUST** hold at least one byte. Views of 0 bytes give 0 bytes with #VMNL_NET_SUCCESS, like an end of stream, except when no byte waits on Linux and Windows, which then fail with #VMNL_NET_EAGAIN.
 */
VMNL_NET_API size_t vmnl_net_socket_stream_receive_views(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error);

/**
 * \brief Stops sending on a stream socket, so the peer receives the end of the stream after the bytes already sent.
 *
 * The socket still receives, and a send fails with #VMNL_NET_EPIPE.
 * A shutdown needs a socket accepted, or seen connected by vmnl_net_socket_stream_connect() or vmnl_net_socket_stream_wait_for(), as Linux abandons a connection in progress at a shutdown.
 * A socket already shut down, or whose connection was reset or aborted, succeeds again.
 * No function stops the receiving, as Windows resets a connection shut down for receiving when bytes arrive.
 * \param netsock Socket to shut down.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock is not an accepted socket, and neither vmnl_net_socket_stream_connect() nor vmnl_net_socket_stream_wait_for() saw it connected, like while its connection is in progress.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 */
VMNL_NET_API bool vmnl_net_socket_stream_shutdown(VmnlNetSocketStream *netsock, VmnlNetError *error);

/**
 * \brief Aborts the connection of a stream socket, then destroys the socket and closes its system socket.
 *
 * A destruction lets the system send the unsent bytes, then ends the stream, as vmnl_net_socket_stream_destroy() describes.
 * An abort drops them and resets the connection, so a receive of the peer then fails with #VMNL_NET_ECONNRESET.
 * On macOS, when the send buffer of the socket was full, the peer may only see the reset at a receive after its next send.
 * After vmnl_net_socket_stream_shutdown(), a peer that received the end of the stream keeps receiving it on Linux and Windows, while macOS gives #VMNL_NET_ECONNRESET.
 * \param netsock Socket to abort, nullable.
 * \remark Destroys the socket like vmnl_net_socket_stream_destroy() when the system refuses the abort, like when it lacks memory.
 */
VMNL_NET_API void vmnl_net_socket_stream_abort(VmnlNetSocketStream *netsock);

/**
 * \brief Destroys a stream socket and closes its system socket.
 *
 * The system then sends the unsent bytes and ends the stream, but may reset the connection instead while received bytes are still unread, as RFC 1122 allows (4.2.2.13).
 * \param netsock Socket to destroy, nullable.
 */
VMNL_NET_API void vmnl_net_socket_stream_destroy(VmnlNetSocketStream *netsock);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_STREAM_H */

/** @} */

/**
 * \example example_socket_stream_basics.c
 * Connects a TCP socket to a listener, sends bytes to the accepted socket, then ends the stream.
 */

/**
 * \example example_socket_stream_echo.c
 * Echoes bytes through a dynamic buffer, which a receive fills and a send empties in place.
 */

/**
 * \example example_socket_stream_client.c
 * Sends each line typed to an echo server, given by its IP address, and prints the bytes it sends back.
 */
