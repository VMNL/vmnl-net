/**
 * \file error.h
 *
 * \defgroup Error Error
 * \addtogroup Error
 * \brief Error codes, and how a function reports a failure.
 *
 * A function that can fail tells it with its return value, and writes the reason to a nullable #VmnlNetError pointer, its last parameter.
 * When a valid result shares the value of a failure, like 0 bytes for an empty datagram, only the error code tells them apart.
 *
 * \attention A pointer parameter **MUST** not be NULL unless documented as nullable, as the library uses it without checking, like the libc. A NULL one is a bug of the caller, not an error code.
 * \remark A destroy function accepts NULL and does nothing, like free().
 *
 * \par Codes
 * - The code is written on every call, #VMNL_NET_SUCCESS included, so it only describes the last call that received it.
 * - E codes are named after errno, F codes are specific to the library.
 * - A code keeps its value on every platform. From 1.0.0, it also keeps it in every version, and the value of a removed code is never reused.
 *
 * \par Handling an error
 * The code tells what to do next, and the table groups the codes by their next step.
 * Each function lists its codes with their exact meaning for the call, which wins over the table.
 *
 * \if MAN
 * The HTML documentation groups the codes in a table.
 * \else
 * | Codes                                                                                                                                                                                                                | Cause                                                                                                                         | Next step                                                         |
 * |----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------|-------------------------------------------------------------------|
 * | #VMNL_NET_EAGAIN                                                                                                                                                                                                     | The call would wait, like a receive with no byte waiting, or a stream connection was still in progress at the end of its wait | Wait for the socket, then call again                              |
 * | #VMNL_NET_ETIMEDOUT of a wait for readable or writable                                                                                                                                                               | None of the events came within the timeout                                                                                    | Wait again, or give up                                            |
 * | #VMNL_NET_EINVAL, #VMNL_NET_ENOTSUP, #VMNL_NET_EAFNOSUPPORT, #VMNL_NET_EISCONN, #VMNL_NET_ENOTCONN, #VMNL_NET_EALREADY                                                                                               | The arguments, or the state of the socket, do not fit the call                                                                | Fix the call                                                      |
 * | #VMNL_NET_ENOMEM, #VMNL_NET_ENOBUFS, #VMNL_NET_EMFILE, #VMNL_NET_ENFILE                                                                                                                                              | The process or the system lacks memory, descriptors or ports, or a buffer is full or at the receive limit of its socket       | Free some, or consume the bytes of the buffer, then call again    |
 * | #VMNL_NET_EACCES, #VMNL_NET_EPERM, #VMNL_NET_EADDRINUSE, #VMNL_NET_EADDRNOTAVAIL                                                                                                                                     | The system refuses the address, its port, or the call                                                                         | Use another address or port, or get the permission the call needs |
 * | #VMNL_NET_ENETDOWN, #VMNL_NET_ENETUNREACH, #VMNL_NET_EHOSTUNREACH                                                                                                                                                    | The network is down, or no route reaches the peer                                                                             | Call again later, or reach another peer                           |
 * | #VMNL_NET_ECONNREFUSED, #VMNL_NET_ECONNRESET, #VMNL_NET_ECONNABORTED, #VMNL_NET_ENETRESET, #VMNL_NET_EPIPE of a stream, and #VMNL_NET_ETIMEDOUT of a send, a receive or a wait for #VMNL_NET_SOCKET_STREAM_CONNECTED | The connection failed, or ended                                                                                               | Destroy the socket, and connect a new one                         |
 * | #VMNL_NET_ECONNREFUSED of a datagram socket                                                                                                                                                                          | An earlier datagram found no receiver                                                                                         | Keep the socket, which still works                                |
 * | #VMNL_NET_EMSGSIZE                                                                                                                                                                                                   | The datagram is larger than the limit, or than the views of a receive                                                         | Send a smaller datagram, or receive into larger views             |
 * | #VMNL_NET_FSYSTEM                                                                                                                                                                                                    | The system gave an error that has no code of its own                                                                          | Read the error list of the function, which tells when it happens  |
 * \endif
 * #VMNL_NET_EINTR and #VMNL_NET_EINPROGRESS never come back from a call, as the library waits again after a signal and a connect succeeds while its connection is in progress.
 *
 * \par Example
 * \snippet{trimleft} example_socket_datagram_basics.c receive_datagram
 *
 * \see \ref example_socket_datagram_basics.c
 * @{
 */

#ifndef VMNL_NET_ERROR_H
#define VMNL_NET_ERROR_H

#include <vmnl/net_api.h>

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Error code written by the functions that can fail.
 */
typedef uint32_t VmnlNetError;

#define VMNL_NET_SUCCESS       UINT32_C(0) /*!< Call succeeded. */
#define VMNL_NET_EINVAL        UINT32_C(1) /*!< Invalid argument. */
#define VMNL_NET_ENOMEM        UINT32_C(2) /*!< Cannot allocate memory. */
#define VMNL_NET_ENOBUFS       UINT32_C(3) /*!< No buffer space available. */
#define VMNL_NET_EAGAIN        UINT32_C(4) /*!< Operation would block, retry later. */
#define VMNL_NET_EINTR         UINT32_C(5) /*!< Interrupted by a signal. */
#define VMNL_NET_ENOTSUP       UINT32_C(6) /*!< Operation not supported. */
#define VMNL_NET_EACCES        UINT32_C(7) /*!< Permission denied, e.g. binding a privileged port. */
#define VMNL_NET_EPERM         UINT32_C(8) /*!< Operation not permitted, e.g. blocked by a firewall. */
#define VMNL_NET_EMFILE        UINT32_C(9) /*!< Too many open files in the process. */
#define VMNL_NET_ENFILE        UINT32_C(10) /*!< Too many open files in the system. */
#define VMNL_NET_EAFNOSUPPORT  UINT32_C(11) /*!< Address family not supported, e.g. IPv6 disabled. */
#define VMNL_NET_EADDRINUSE    UINT32_C(12) /*!< Address already in use. */
#define VMNL_NET_EADDRNOTAVAIL UINT32_C(13) /*!< Address not available on this host. */
#define VMNL_NET_ENETDOWN      UINT32_C(14) /*!< Network is down. */
#define VMNL_NET_ENETUNREACH   UINT32_C(15) /*!< Network is unreachable. */
#define VMNL_NET_ENETRESET     UINT32_C(16) /*!< Connection dropped by a network reset. */
#define VMNL_NET_EHOSTUNREACH  UINT32_C(17) /*!< No route to host. */
#define VMNL_NET_EINPROGRESS   UINT32_C(18) /*!< Non-blocking connection in progress. */
#define VMNL_NET_EALREADY      UINT32_C(19) /*!< Connection already in progress. */
#define VMNL_NET_EISCONN       UINT32_C(20) /*!< Socket already connected. */
#define VMNL_NET_ENOTCONN      UINT32_C(21) /*!< Socket not connected. */
#define VMNL_NET_ECONNREFUSED  UINT32_C(22) /*!< Connection refused by the peer. */
#define VMNL_NET_ECONNRESET    UINT32_C(23) /*!< Connection reset by the peer. */
#define VMNL_NET_ECONNABORTED  UINT32_C(24) /*!< Connection aborted by this host. */
#define VMNL_NET_ETIMEDOUT     UINT32_C(25) /*!< Timed out, like a connection or a wait. */
#define VMNL_NET_EPIPE         UINT32_C(26) /*!< Writing to a closed connection. */
#define VMNL_NET_EMSGSIZE      UINT32_C(27) /*!< Message too large for the socket, e.g. a datagram. */
#define VMNL_NET_FSYSTEM       UINT32_C(42) /*!< An OS call failed with an error that has no dedicated code (errno, GetLastError() or WSAGetLastError()). */

/**
 * \brief Gets the message of an error code.
 * \param error Error code.
 * \return Static string, never NULL, "Unknown error" for a code the library does not define.
 * \remark Thread-safe, without allocation.
 */
VMNL_NET_API const char *vmnl_net_error_as_string(VmnlNetError error);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_ERROR_H */

/** @} */
