/**
 * \file socket_system_internal.h
 * \defgroup SocketSystem System socket
 * \addtogroup SocketSystem
 * \brief Internal wrapper over the BSD sockets and Winsock2.
 *
 * The wrapper merges the BSD sockets and Winsock2 into one set of functions, which each kind with a system socket reuses instead of calling the systems itself.
 * A socket is always non-blocking and not inherited by child processes, except for a short window after the open and the accept on macOS. An IPv6 socket also reaches IPv4 peers.
 * A system failure is translated into a code of the library through vmnl_net_error_from_last_system().
 * @{
 */

#ifndef VMNL_NET_SOCKET_SYSTEM_INTERNAL_H
#define VMNL_NET_SOCKET_SYSTEM_INTERNAL_H

#include <vmnl/net/buffer.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/handle.h>
#include <vmnl/net/socket.h>

#include "address/address_internal.h"
#include "error/error_internal.h"

#include <limits.h>

/**
 * \def VMNL_NET_SOCKET_SYSTEM_INVALID
 * \brief Handle that socket() and accept() return on failure.
 * \remark INVALID_SOCKET on Windows, -1 elsewhere.
 */
/**
 * \def VMNL_NET_SOCKET_SYSTEM_SHUTDOWN_SEND
 * \brief Direction that vmnl_net_socket_system_shutdown() closes.
 * \remark SD_SEND on Windows, SHUT_WR elsewhere.
 */
#ifdef _WIN32
#include <winsock2.h>

#define VMNL_NET_SOCKET_SYSTEM_INVALID       INVALID_SOCKET
#define VMNL_NET_SOCKET_SYSTEM_SHUTDOWN_SEND SD_SEND

_Static_assert(sizeof(VmnlNetBufferView) == sizeof(WSABUF), "a VmnlNetBufferView must have the layout of a WSABUF");
_Static_assert(offsetof(VmnlNetBufferView, size) == offsetof(WSABUF, len), "a VmnlNetBufferView must have the layout of a WSABUF");
_Static_assert(offsetof(VmnlNetBufferView, data) == offsetof(WSABUF, buf), "a VmnlNetBufferView must have the layout of a WSABUF");
#else
#include <netinet/tcp.h>

#define VMNL_NET_SOCKET_SYSTEM_INVALID       (-1)
#define VMNL_NET_SOCKET_SYSTEM_SHUTDOWN_SEND SHUT_WR

_Static_assert(sizeof(VmnlNetBufferView) == sizeof(struct iovec), "a VmnlNetBufferView must have the layout of a struct iovec");
_Static_assert(offsetof(VmnlNetBufferView, data) == offsetof(struct iovec, iov_base), "a VmnlNetBufferView must have the layout of a struct iovec");
_Static_assert(offsetof(VmnlNetBufferView, size) == offsetof(struct iovec, iov_len), "a VmnlNetBufferView must have the layout of a struct iovec");
#endif

#define VMNL_NET_SOCKET_SYSTEM_MACOS_SEND_BUFFER_SIZE 65536 /*!< Send buffer of a datagram socket on macOS, whose default of 9216 bytes refuses larger datagrams. */

#ifdef __cplusplus
extern "C" {
#endif

#define VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED UINT32_C(1) /*!< A connection completed, seen by vmnl_net_socket_system_connect(), vmnl_net_socket_system_await_connection() or vmnl_net_socket_system_accept(). Windows reports a connected stream socket like a connecting one, except through poll(), which waits on a full send buffer. */
#define VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER  UINT32_C(2) /*!< vmnl_net_socket_system_connect() started or completed a connection, or vmnl_net_socket_system_accept() gave the socket. macOS answers the same through poll(), SO_ERROR and getpeername() for a stream socket never connected and for one connecting, and a datagram socket refuses an address once it has a peer. */

/**
 * \brief System socket, its address family, its type and two events the system cannot report again.
 */
struct VmnlNetSocketSystem {
    VmnlNetHandle handle; /*!< System socket, a SOCKET on Windows and a file descriptor elsewhere. */
    int family; /*!< AF_INET or AF_INET6, used to convert the addresses passed to the socket. */
    int type; /*!< SOCK_STREAM or SOCK_DGRAM, used where datagram and stream sockets behave differently. */
    uint32_t flags; /*!< #VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER and #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED, 0 at the open. They are only ever added, as they record what happened, not the current state of the connection, which a reset may have ended since. vmnl_net_socket_system_await_connection(), vmnl_net_socket_system_shutdown() and the stream connect of POSIX decide on #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED alone, without a system call. */
};

/**
 * \brief Opens a system socket, non-blocking and not inherited by child processes.
 * \param family AF_INET or AF_INET6.
 * \param type SOCK_STREAM or SOCK_DGRAM.
 * \param netsock Socket opened, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: the host does not support \p family, like AF_INET6 without IPv6.
 * - #VMNL_NET_EMFILE: no descriptor is left for the process.
 * - #VMNL_NET_ENFILE: no file is left for the system, on POSIX.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory.
 * - #VMNL_NET_EACCES: the system denies the creation, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - A translated error of vmnl_net_socket_system_non_blocking() on Windows, or an error of vmnl_net_socket_system_set_option().
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Opens the socket with SOCK_NONBLOCK and SOCK_CLOEXEC where the system has them, like Linux.
 * \remark Calls vmnl_net_socket_system_non_blocking() and vmnl_net_socket_system_no_inheritance() after the open where the system lacks these flags, like macOS, and ignores the result of the first, as fcntl() only fails with EBADF there. A program that another thread executes between the open and vmnl_net_socket_system_no_inheritance() then inherits the socket.
 * \remark Creates the socket not inherited with WSA_FLAG_NO_HANDLE_INHERIT on Windows, then calls vmnl_net_socket_system_non_blocking().
 * \remark Clears IPV6_V6ONLY on an AF_INET6 socket, as its default differs between systems, so the socket also reaches IPv4 peers through their address mapped as ::ffff:a.b.c.d.
 * \remark Clears SIO_UDP_CONNRESET and SIO_UDP_NETRESET on a datagram socket, on Windows, which reports the ICMP errors on every UDP socket while POSIX reports a port unreachable on a connected socket only. vmnl_net_socket_system_connect() sets SIO_UDP_CONNRESET again.
 * \remark Sets SO_EXCLUSIVEADDRUSE on a datagram socket, on Windows, so another socket cannot bind a specific address on the port of a socket bound to the wildcard address and take its datagrams, as Linux and macOS refuse it.
 * \remark Sets SO_SNDBUF to #VMNL_NET_SOCKET_SYSTEM_MACOS_SEND_BUFFER_SIZE on a datagram socket of macOS, so the largest datagram passes on every system.
 * \remark Sets SONPX_SETOPTSHUT of SO_NP_EXTENSIONS, which _DARWIN_C_SOURCE exposes, on a stream socket of macOS, which the sockets it accepts inherit, so the options succeed once both directions are shut down, like on Linux and Windows.
 * \remark Closes the socket if one of its settings fails.
 * \attention A context **MUST** exist while the socket is open, as the contexts start Winsock on Windows.
 */
bool vmnl_net_socket_system_open(int family, int type, struct VmnlNetSocketSystem *netsock, VmnlNetError *error);

/**
 * \brief Gets the local address of a socket.
 * \param netsock Socket to read.
 * \param address Local address, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p netsock is not bound, on Windows.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Calls getsockname(), which gives the port the system chose after a bind to #VMNL_NET_ADDRESS_ANY_PORT.
 * \remark An unbound socket gives the wildcard address of its family with port 0 on POSIX, while Windows refuses it with WSAEINVAL.
 */
bool vmnl_net_socket_system_local_address(const struct VmnlNetSocketSystem *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Gets the address of the peer of a connected socket.
 * \param netsock Socket to read.
 * \param address Address of the peer, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock is not connected, or its connection has not completed yet on POSIX.
 * - #VMNL_NET_EINVAL: the connection of a stream socket failed, on macOS.
 * - #VMNL_NET_ENOBUFS: the system lacks resources, on POSIX.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Calls getpeername(), which Windows answers while a stream connection is in progress.
 */
bool vmnl_net_socket_system_peer_address(const struct VmnlNetSocketSystem *netsock, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Waits until the connection of a socket completes, and gives its result.
 * \param netsock Socket to wait for.
 * \param timeout Nanoseconds to wait, 0 to check without waiting, #VMNL_NET_CLOCK_INF to wait without limit.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock has no peer, its connection failed and the system no longer reports the error, or at times its connection to a wildcard address failed on Windows.
 * - #VMNL_NET_EAGAIN: the connection did not complete within \p timeout.
 * - #VMNL_NET_ETIMEDOUT: the system gave up on the connection.
 * - The error of a failed connection, like #VMNL_NET_ECONNREFUSED, once on POSIX and at each call on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - Another error of vmnl_net_socket_system_wait_for(), or of vmnl_net_socket_system_peer_address() other than #VMNL_NET_EINVAL.
 * \return true if the connection completed, false otherwise.
 * \remark Succeeds without a system call once \p netsock has #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED, and fails without one when it lacks #VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER, as macOS and Windows would wait the whole \p timeout for a socket never connected.
 * \remark Waits for #VMNL_NET_SOCKET_WRITABLE, which comes once the connection completed or failed, then reads SO_ERROR, then the address of the peer. The address is read only after the wait, as Windows gives it while the connection is in progress.
 * \remark POSIX clears SO_ERROR once read, so a failed connection then gives #VMNL_NET_ENOTCONN, through getpeername(), which fails with ENOTCONN on Linux and EINVAL on macOS. Windows keeps the error, except at times after a connection to a wildcard address, where SO_ERROR is 0 and getpeername() fails.
 * \remark A reset of the peer after the connection completed and before the wait gives ECONNRESET through SO_ERROR on POSIX, while Windows reports the connection completed and gives the reset at the next call.
 * \remark Gives #VMNL_NET_EAGAIN for the #VMNL_NET_ETIMEDOUT of vmnl_net_socket_system_wait_for(), so ETIMEDOUT only means that the system gave up, which Windows then gives at each call.
 * \remark Adds #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED on success.
 */
bool vmnl_net_socket_system_await_connection(struct VmnlNetSocketSystem *netsock, uint64_t timeout, VmnlNetError *error);

/**
 * \brief Sets an integer option of a socket.
 * \param netsock Socket to set.
 * \param level Level of the option, like SOL_SOCKET or IPPROTO_TCP.
 * \param name Option to set, like SO_KEEPALIVE.
 * \param value Value of the option.
 * \param error Error code of the call, nullable, a translated system error on failure.
 * \return true on success, false otherwise.
 * \remark Passes \p value through a const char pointer, which Windows requires and POSIX accepts.
 * \remark Passes \p name to the system unchanged, so its caller hides or documents how the option differs between systems.
 */
bool vmnl_net_socket_system_set_option(struct VmnlNetSocketSystem *netsock, int level, int name, int value, VmnlNetError *error);

/**
 * \brief Makes a socket non-blocking.
 *
 * A call that would wait then fails with #VMNL_NET_EAGAIN.
 * \param netsock Socket to set.
 * \return true on success, false otherwise, with the error in errno, or WSAGetLastError() on Windows.
 * \remark Sets O_NONBLOCK with fcntl() on macOS, and FIONBIO with ioctlsocket() on Windows.
 * \remark Exists on macOS and Windows only, as Linux opens with SOCK_NONBLOCK.
 * \attention \p netsock **MUST** be a socket just opened, as fcntl() replaces its other status flags, which such a socket does not have.
 */
bool vmnl_net_socket_system_non_blocking(struct VmnlNetSocketSystem *netsock);

/**
 * \brief Keeps a socket out of the child processes.
 * \param netsock Socket to set.
 * \remark Sets FD_CLOEXEC with fcntl() on macOS, and clears HANDLE_FLAG_INHERIT with SetHandleInformation() on Windows, and ignores their result, as every caller goes on without it.
 * \remark Exists on macOS and Windows only, as Linux opens and accepts with SOCK_CLOEXEC.
 */
void vmnl_net_socket_system_no_inheritance(struct VmnlNetSocketSystem *netsock);

/**
 * \brief Lets a listener rebind a port whose connections wait in TIME_WAIT.
 *
 * Linux and Windows still refuse a second listener on the same address and port, or on the same port when either address is the wildcard.
 * macOS lets some addresses share a listening port, as the \ref SocketListener page tells.
 * \param netsock Socket to set.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Sets SO_REUSEADDR on POSIX. Windows gets SO_EXCLUSIVEADDRUSE instead, as its SO_REUSEADDR lets another socket take a port in use.
 * \attention It **MUST** be called before vmnl_net_socket_system_bind().
 */
bool vmnl_net_socket_system_reuse_address(struct VmnlNetSocketSystem *netsock, VmnlNetError *error);

/**
 * \brief Sends the small writes of a stream socket at once, instead of grouping them.
 * \param netsock Socket to set.
 * \param enabled true to send at once, false to let the system group the writes with Nagle's algorithm.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Sets TCP_NODELAY.
 * \attention \p netsock **MUST** be a stream socket.
 */
static inline bool vmnl_net_socket_system_set_no_delay(struct VmnlNetSocketSystem *netsock, bool enabled, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_option(netsock, IPPROTO_TCP, TCP_NODELAY, (int) enabled, error);
}

/**
 * \brief Sends probes on an idle stream socket, to detect a peer that disappeared.
 * \param netsock Socket to set.
 * \param enabled true to send the probes, false to stop them.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Sets SO_KEEPALIVE, with the system's delays.
 */
static inline bool vmnl_net_socket_system_set_keep_alive(struct VmnlNetSocketSystem *netsock, bool enabled, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_option(netsock, SOL_SOCKET, SO_KEEPALIVE, (int) enabled, error);
}

/**
 * \brief Sets the size of the system's receive buffer.
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p size is 0 or greater than INT_MAX.
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Sets SO_RCVBUF. Linux doubles the size, for its own bookkeeping.
 * \remark Refuses a \p size of 0 itself, as only macOS refuses it, while Linux takes its minimum and Windows no buffer.
 */
bool vmnl_net_socket_system_set_receive_buffer_size(struct VmnlNetSocketSystem *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Sets the size of the system's send buffer.
 * \param netsock Socket to set.
 * \param size Size of the buffer, in bytes.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EINVAL: \p size is 0 or greater than INT_MAX.
 * - #VMNL_NET_ENETRESET: the connection timed out with keep-alive enabled, on Windows.
 * - #VMNL_NET_ENOTCONN: keep-alive dropped the connection earlier, on Windows.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Sets SO_SNDBUF. Linux doubles the size, for its own bookkeeping.
 * \remark Refuses a \p size of 0 itself, as only macOS refuses it, while Linux takes its minimum and Windows no buffer.
 */
bool vmnl_net_socket_system_set_send_buffer_size(struct VmnlNetSocketSystem *netsock, size_t size, VmnlNetError *error);

/**
 * \brief Lets a datagram socket send to a broadcast address, like 255.255.255.255.
 * \param netsock Socket to set.
 * \param enabled true to allow the broadcast, false to forbid it.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on macOS.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Sets SO_BROADCAST. An IPv6 socket broadcasts to IPv4 peers through ::ffff:255.255.255.255, as IPv6 itself has no broadcast.
 * \remark The systems check the option at different times. Without it, an AF_INET socket gets EACCES for a send to 255.255.255.255 with an address on every system, while Linux also refuses the connect to it, macOS accepts the connect and refuses the next sends, and Windows accepts the connect and the next sends. An AF_INET6 socket sends to ::ffff:255.255.255.255 without it on Windows.
 * \remark A socket connected to 255.255.255.255 with the option keeps sending to it once the option is cleared on Windows and on an AF_INET socket of Linux, while macOS and an AF_INET6 socket of Linux refuse the send with EACCES.
 */
static inline bool vmnl_net_socket_system_set_broadcast(struct VmnlNetSocketSystem *netsock, bool enabled, VmnlNetError *error)
{
    return vmnl_net_socket_system_set_option(netsock, SOL_SOCKET, SO_BROADCAST, (int) enabled, error);
}

/**
 * \brief Binds a socket to a local address.
 * \param netsock Socket to bind.
 * \param address Local address, with #VMNL_NET_ADDRESS_ANY_PORT to let the system choose the port.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is an IPv6 address and \p netsock an AF_INET socket.
 * - #VMNL_NET_EADDRINUSE: another socket holds \p address, or no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT on Linux.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address does not belong to the host, or no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT on macOS.
 * - #VMNL_NET_EACCES: the port needs privileges, like a port below 1024 on Linux, or on an address other than the wildcard on macOS, or, on Windows, a socket on the wildcard holds the port with SO_EXCLUSIVEADDRUSE and \p address is a specific address of its version, or the IPv4 wildcard while that socket is an AF_INET6 one.
 * - #VMNL_NET_EINVAL: \p netsock is already bound, or a link-local \p address has scope 0 on Linux or a scope naming no interface on macOS.
 * - #VMNL_NET_FSYSTEM: a link-local \p address has a scope naming no interface, on Linux.
 * - #VMNL_NET_ENOBUFS: no ephemeral port is left for #VMNL_NET_ADDRESS_ANY_PORT, on Windows.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Converts \p address for the family of \p netsock, an IPv4 address staying mapped on an AF_INET6 socket.
 * \remark Passes a broadcast address to the system. Linux binds 255.255.255.255, while macOS and Windows refuse it with EADDRNOTAVAIL.
 */
bool vmnl_net_socket_system_bind(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Makes a stream socket accept connections.
 * \param netsock Socket to listen on.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EADDRINUSE: another socket listens on the same port.
 * - #VMNL_NET_EACCES: the process lacks privileges, on macOS.
 * - #VMNL_NET_EMFILE: no descriptor is left, on Windows.
 * - #VMNL_NET_ENOBUFS: the system lacks buffers, on Windows.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Asks for a backlog of SOMAXCONN, which the system caps with its own limit, like somaxconn on Linux.
 * \remark POSIX binds an unbound socket to a port of its choice, while Windows refuses it, so the listeners bind first.
 * \attention \p netsock **MUST** be a bound stream socket that never connected.
 */
bool vmnl_net_socket_system_listen(struct VmnlNetSocketSystem *netsock, VmnlNetError *error);

/**
 * \brief Accepts a connection waiting on a listening socket.
 * \param netsock Listening socket.
 * \param peer Accepted socket, unchanged on failure.
 * \param address Address of the peer, NULL to skip it, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAGAIN: no connection is waiting.
 * - #VMNL_NET_ECONNABORTED: a waiting connection was aborted, on POSIX.
 * - #VMNL_NET_ECONNRESET: the peer closed a waiting connection, on Windows.
 * - #VMNL_NET_EINVAL: \p netsock is not listening.
 * - #VMNL_NET_EMFILE: no descriptor is left for the process.
 * - #VMNL_NET_ENFILE: no file is left for the system, on POSIX.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory.
 * - #VMNL_NET_EPERM: a firewall rule forbids the connection, on Linux.
 * - #VMNL_NET_ENETDOWN, #VMNL_NET_ENETUNREACH, #VMNL_NET_EHOSTUNREACH, #VMNL_NET_ENOTSUP or #VMNL_NET_FSYSTEM: a network error was pending on the new connection, on Linux, which advises a retry like #VMNL_NET_EAGAIN.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Accepts with accept4() and SOCK_NONBLOCK and SOCK_CLOEXEC on Linux, which _GNU_SOURCE exposes, as Linux does not copy O_NONBLOCK from the listening socket.
 * \remark Leaves the accepted socket non-blocking like the listening one, as accept() copies O_NONBLOCK on macOS, and Windows gives the accepted socket the properties of the listening one.
 * \remark Keeps the accepted socket out of the child processes with vmnl_net_socket_system_no_inheritance() where the system lacks SOCK_CLOEXEC, as accept() does not copy FD_CLOEXEC on macOS.
 * \remark A program that another thread executes between the accept and vmnl_net_socket_system_no_inheritance() inherits the socket, on macOS.
 * \remark The accepted socket gets the peer's family, AF_INET6 for an IPv4 peer of an AF_INET6 listener.
 * \remark The accepted socket starts with #VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER and #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED, as its connection already completed.
 */
bool vmnl_net_socket_system_accept(struct VmnlNetSocketSystem *netsock, struct VmnlNetSocketSystem *peer, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Starts a connection to a remote address.
 * \param netsock Socket to connect.
 * \param address Remote address.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is an IPv6 address and \p netsock an AF_INET socket.
 * - #VMNL_NET_EALREADY: a previous connection has not completed yet.
 * - #VMNL_NET_EISCONN: \p netsock is a stream socket already connected.
 * - #VMNL_NET_ECONNABORTED: a previous connection failed and a call gave its error, once on Linux, which starts a new connection at the next call.
 * - #VMNL_NET_ECONNREFUSED: no socket listens at \p address, a previous stream connection was refused and no call gave its error yet on Linux, or an earlier datagram found no receiver on macOS.
 * - #VMNL_NET_ETIMEDOUT: the connection timed out.
 * - #VMNL_NET_ENETUNREACH: no network reaches \p address.
 * - #VMNL_NET_EHOSTUNREACH: no route reaches \p address.
 * - #VMNL_NET_ECONNRESET: the remote host reset the connection, on macOS.
 * - #VMNL_NET_EACCES: \p address is a broadcast address without vmnl_net_socket_system_set_broadcast(), or a firewall or a security rule forbids the connection, on Linux.
 * - #VMNL_NET_EPERM: the same cases as #VMNL_NET_EACCES, on Linux.
 * - #VMNL_NET_EADDRINUSE: the local address is already in use.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address is a wildcard like 0.0.0.0 on a datagram socket of Windows, its port is 0 on macOS or on a stream socket of Windows, or no ephemeral port is left on Linux.
 * - #VMNL_NET_EAGAIN: the routing cache lacks entries, on Linux.
 * - #VMNL_NET_EINVAL: a link-local \p address has a scope naming no interface, on macOS.
 * - #VMNL_NET_ENOBUFS: the system lacks buffers, on macOS and Windows.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - Any other translated system error.
 * \return true if the connection completed or started, false otherwise.
 * \remark Converts \p address for the family of \p netsock, like vmnl_net_socket_system_bind().
 * \remark A stream connection that starts without completing, with EINPROGRESS on POSIX and WSAEWOULDBLOCK on Windows, succeeds and sets #VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER only, and vmnl_net_socket_system_await_connection() then gives its result. A completed connection, like any datagram connection, also sets #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED.
 * \remark A new connect on a connecting stream socket fails with EALREADY everywhere. Once connected, Linux accepts the first new connect while macOS and Windows give EISCONN, so a connect() that succeeds on a stream socket with #VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER adds #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED and gives #VMNL_NET_EISCONN.
 * \remark Fails with #VMNL_NET_EISCONN without a system call on a stream socket with #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED, on POSIX, as Linux starts a new connection once the peer reset it and macOS gives the reset then EINVAL, while Windows gives EISCONN.
 * \remark After a failed stream connection, Linux gives its error while no call gave it, then ECONNABORTED, macOS refuses the connect with an error that changes with its version, and Windows starts a new connection.
 * \remark Passes a wildcard address and port 0 to the system. Linux and macOS connect a datagram socket to the host itself for a wildcard, while Windows refuses it. Port 0 fails on macOS, and on Windows for a stream socket, while Linux refuses the stream connection later.
 * \remark macOS reports a refusal pending on a datagram socket at the connect, and connects the socket anyway, so the connect fails while macOS then refuses an address with EISCONN.
 * \remark Sets SIO_UDP_CONNRESET again once a datagram socket is connected, on Windows, and gives false if this fails, while the socket stays connected with both flags.
 * \attention \p netsock **MUST** never listen.
 */
bool vmnl_net_socket_system_connect(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Waits until a socket can receive or send.
 *
 * Calls poll() on POSIX and WSAPoll() on Windows with the time left in milliseconds, rounded up so less than a millisecond left still sleeps instead of polling again at once, and capped at INT_MAX.
 * Calls them again while \p timeout has not passed, like after a capped timeout, so #VMNL_NET_CLOCK_INF waits without limit, and after the EINTR that a handled signal gives on POSIX, so the wait never reports it.
 * \param netsock Socket to wait for.
 * \param events Events to wait for, #VMNL_NET_SOCKET_READABLE, #VMNL_NET_SOCKET_WRITABLE or both.
 * \param timeout Nanoseconds to wait, 0 to check without waiting, #VMNL_NET_CLOCK_INF to wait without limit.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ETIMEDOUT: none of \p events came within \p timeout.
 * - #VMNL_NET_ENOMEM, #VMNL_NET_ENOBUFS, or #VMNL_NET_EAGAIN on macOS: the system lacks memory.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return Events of \p events that came, every one of \p events when POLLERR, POLLHUP or POLLNVAL tells that the next call reports an error, 0 on failure.
 * \remark Asks POLLIN for #VMNL_NET_SOCKET_READABLE and POLLOUT for #VMNL_NET_SOCKET_WRITABLE, never POLLPRI, which makes WSAPoll() fail.
 * \attention \p events **MUST** hold no other event than #VMNL_NET_SOCKET_READABLE and #VMNL_NET_SOCKET_WRITABLE, as it indexes a table of 4 entries.
 * \remark A stream socket never connected is ready at once on Linux, while macOS and Windows wait the whole \p timeout.
 * \remark A refused stream connection is ready at once on POSIX, and after about 2 seconds on Windows.
 */
VmnlNetSocketEvents vmnl_net_socket_system_wait_for(const struct VmnlNetSocketSystem *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error);

/**
 * \brief Sends one datagram to an address, or bytes on a connected socket.
 *
 * A datagram socket sends one datagram, whole or not at all. A stream socket, with a NULL \p address, sends bytes on its connection, maybe only part of them.
 * \param netsock Socket to send on, a datagram socket unless \p address is NULL.
 * \param address Address of the recipient, NULL for a connected socket.
 * \param views Bytes to send, in order.
 * \param nviews Number of elements of \p views.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAFNOSUPPORT: \p address is an IPv6 address and \p netsock an AF_INET socket.
 * - #VMNL_NET_EISCONN: \p address is not NULL and \p netsock has a peer.
 * - #VMNL_NET_EMSGSIZE: the datagram is too large for the socket.
 * - #VMNL_NET_EAGAIN: the system's send buffer is full, the connection is in progress, or no ephemeral port is left for an unbound socket on Linux.
 * - #VMNL_NET_EACCES: \p address is 255.255.255.255 without vmnl_net_socket_system_set_broadcast(), a directed broadcast address without it or a prohibit route reaches it on Linux, or the peer is a broadcast address once the option is cleared, on macOS and on an AF_INET6 socket of Linux.
 * - #VMNL_NET_ENOTCONN: \p address is NULL and \p netsock is not connected, a stream socket was never connected on macOS and Windows, or keep-alive dropped its connection earlier on Windows.
 * - #VMNL_NET_EPIPE: vmnl_net_socket_system_shutdown() stopped sending, a stream socket was never connected on Linux, its connection failed on POSIX, or the peer reset the connection on macOS and on Linux once a call gave #VMNL_NET_ECONNRESET.
 * - #VMNL_NET_ECONNREFUSED: the connection of a stream socket failed, once on Linux while its error was not read, and at each call on Windows, or an earlier datagram of a connected datagram socket found no receiver, on POSIX.
 * - #VMNL_NET_ECONNRESET: the peer reset the connection, once on Linux, and at each call on Windows.
 * - #VMNL_NET_ETIMEDOUT: the peer stopped acknowledging the data, on Linux.
 * - #VMNL_NET_ECONNABORTED: the connection failed, like on a timeout, on Windows.
 * - #VMNL_NET_ENETRESET: keep-alive detected a failure, on Windows.
 * - #VMNL_NET_ENETUNREACH or #VMNL_NET_EHOSTUNREACH: no route reaches \p address, or the peer of a stream socket on macOS.
 * - #VMNL_NET_ENETDOWN: the local interface is down on macOS, or the network subsystem failed on Windows.
 * - #VMNL_NET_EADDRNOTAVAIL: \p address is a wildcard on Windows, its port is 0 on an AF_INET6 socket on macOS, or the local address is no longer available on macOS.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS, or the port of \p address is 0 or a blackhole route reaches \p address on Linux.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory.
 * - Any other translated system error.
 * \return Number of bytes sent, the whole datagram on a datagram socket, maybe less than \p views hold on a stream socket, 0 with #VMNL_NET_SUCCESS for an empty datagram, 0 on failure.
 * \remark Never raises SIGPIPE.
 * \remark Checks the number of views, never the views themselves, so the cost does not depend on their number. More than #VMNL_NET_SOCKET_MAX_VIEWS give #VMNL_NET_EINVAL, where Linux and macOS give EMSGSIZE and Windows takes them, as #VMNL_NET_EMSGSIZE already means a datagram too large or cut. Views of 0 bytes, or of more than INT_MAX bytes in all, go to the system unchecked.
 * \remark Refuses \p address on a socket with a peer, as macOS refuses it while Linux and Windows send to \p address. Then converts \p address like vmnl_net_socket_system_bind().
 * \remark Passes the size of the datagram to the system. IPv4 refuses more than 65507 bytes with EMSGSIZE and IPv6 takes up to 65527, while macOS accepted 65528 bytes over IPv6 without an error and lost them.
 * \remark Passes a wildcard address and port 0 to the system. A wildcard reaches the host itself on Linux, fails with EHOSTUNREACH on macOS and with WSAEADDRNOTAVAIL on Windows. Port 0 fails with EINVAL on Linux and with EADDRNOTAVAIL on an AF_INET6 socket of macOS, while Windows and an AF_INET socket of macOS send the datagram.
 * \remark Gives #VMNL_NET_EAGAIN for the ENOTCONN of macOS and Windows while the connection of a stream socket is in progress, where Linux gives EAGAIN. A socket with #VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER and without #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED is connecting on macOS, as a failed connection gives EPIPE there. Windows gives ENOTCONN in both cases, so it reads SO_ERROR on this error path only, 0 while connecting and the error of a failed connection, which Windows keeps.
 * \remark Gives the answer of the system after a failed stream connection, as the systems keep the error differently. A connection that failed while its error was not read gives ECONNREFUSED then EPIPE on Linux, EPIPE on macOS, and the error of SO_ERROR at each call on Windows.
 */
size_t vmnl_net_socket_system_send_to(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error);

/**
 * \brief Receives one datagram and the address of its sender, or bytes from a connected socket.
 *
 * A datagram socket receives one datagram. A stream socket, with a NULL \p address, receives the bytes waiting, maybe only part of them.
 * \param netsock Socket to receive from.
 * \param views Space to fill, in order.
 * \param nviews Number of elements of \p views.
 * \param address Address of the sender, NULL to skip it, unchanged on failure.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_EAGAIN: nothing is waiting, an unbound datagram socket included, or the connection is in progress.
 * - #VMNL_NET_EMSGSIZE: the datagram was larger than \p views, and its end is lost.
 * - #VMNL_NET_ECONNREFUSED: an earlier datagram found no receiver on a connected datagram socket, or the connection of a stream socket failed, once on POSIX while its error was not read, and at each call on Windows.
 * - #VMNL_NET_ENOTCONN: a stream socket was never connected on POSIX, or keep-alive dropped its connection earlier on Windows.
 * - #VMNL_NET_ECONNRESET: the peer reset the connection, once on POSIX, and at each call on Windows.
 * - #VMNL_NET_ETIMEDOUT: the connection timed out.
 * - #VMNL_NET_ECONNABORTED: the connection failed, like on a timeout, on Windows.
 * - #VMNL_NET_ENETRESET: keep-alive detected a failure, on Windows.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - #VMNL_NET_EINVAL: \p nviews is 0 or more than #VMNL_NET_SOCKET_MAX_VIEWS, or a stream socket was never connected on Windows, which refuses a socket never bound.
 * - #VMNL_NET_ENOBUFS or #VMNL_NET_ENOMEM: the system lacks memory, on POSIX.
 * - Any other translated system error.
 * \return Number of bytes received, 0 with #VMNL_NET_SUCCESS for an empty datagram or the end of a stream, 0 on failure.
 * \remark Gives #VMNL_NET_EAGAIN for the ENOTCONN of Windows while the connection of a stream socket is in progress, where POSIX gives EAGAIN. Windows gives ENOTCONN after a failed connection too, so it reads SO_ERROR on this error path only, like vmnl_net_socket_system_send_to().
 * \remark Checks the number of views, never the views themselves, so the cost does not depend on their number. More than #VMNL_NET_SOCKET_MAX_VIEWS give #VMNL_NET_EINVAL, where Linux and macOS give EMSGSIZE and Windows takes them, as #VMNL_NET_EMSGSIZE already means a datagram too large or cut. Views of more than INT_MAX bytes in all go to the system unchecked.
 * \remark Views of 0 bytes reach the system. A datagram then loses its bytes with #VMNL_NET_EMSGSIZE, an empty one too on macOS, and a stream gives 0 bytes with #VMNL_NET_SUCCESS, like its end, or #VMNL_NET_EAGAIN on Linux and Windows when no byte waits.
 * \remark Windows refuses a receive on an unbound datagram socket with WSAEINVAL, which gives #VMNL_NET_EAGAIN here, like POSIX.
 * \remark Gives the answer of the system after a failed stream connection or a reset of the peer. POSIX gives 0 bytes with #VMNL_NET_SUCCESS, like an end of stream, once the error was read, and Windows gives the error at each call, from SO_ERROR after a failed connection.
 * \attention \p address **MUST** be NULL on a stream socket, as the system then never writes the address it reads.
 */
size_t vmnl_net_socket_system_receive_from(struct VmnlNetSocketSystem *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetAddress *address, VmnlNetError *error);

/**
 * \brief Stops sending on a connected socket, so the peer receives the end of the stream after the bytes already sent.
 * \param netsock Socket to shut down.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOTCONN: \p netsock lacks #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED, like while its connection is in progress.
 * - #VMNL_NET_ENETDOWN: the network subsystem failed, on Windows.
 * - Any other translated system error.
 * \return true on success, false otherwise.
 * \remark Closes the sending side only, and the socket still receives. Windows resets a connection shut down for receiving when bytes arrive, unlike POSIX, so no function closes the receiving side.
 * \remark Fails without a system call when \p netsock lacks #VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED, as Linux abandons a connection in progress at a shutdown, while Windows refuses it with ENOTCONN.
 * \remark Succeeds when the connection is already gone, with ECONNRESET or ECONNABORTED, which Windows documents after a reset or a failure of the connection, or with ENOTCONN, which macOS gives to a socket already shut down and POSIX to a reset one.
 * \remark Closing a TCP socket with received bytes still unread may reset the connection instead of ending it, as RFC 1122 allows (4.2.2.13).
 */
bool vmnl_net_socket_system_shutdown(struct VmnlNetSocketSystem *netsock, VmnlNetError *error);

/**
 * \brief Aborts the connection of a socket, then closes it.
 * \param netsock Socket to abort.
 * \remark Sets SO_LINGER to 0 seconds before vmnl_net_socket_system_close(), so that the close drops the unsent bytes and resets the connection, which Microsoft calls an abortive close.
 * \remark Ignores a failure of setsockopt(), as the close then ends the connection normally.
 */
void vmnl_net_socket_system_abort(struct VmnlNetSocketSystem *netsock);

/**
 * \brief Closes a socket.
 * \param netsock Socket to close.
 * \remark Calls close() on POSIX and closesocket() on Windows, and ignores their errors.
 */
void vmnl_net_socket_system_close(struct VmnlNetSocketSystem *netsock);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_SOCKET_SYSTEM_INTERNAL_H */

/** @} */
