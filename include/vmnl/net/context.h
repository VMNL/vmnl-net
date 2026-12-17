/**
 * \file context.h
 *
 * \defgroup Context Context
 * \addtogroup Context
 * \brief State shared by objects, such as the timers, used by one thread at a time.
 *
 * A context holds the timers, and has no lock.
 * No socket function takes a context, but a socket needs one alive while it is open, on every system, as the contexts start Winsock, the sockets of Windows.
 * A socket does not use its context otherwise, so a thread other than the one that uses the context can use it.
 *
 * \par Threads
 * The library has no lock, so each object, a context, a socket, a buffer or a timer, is used by one thread at a time.
 * Several threads can create and destroy their own contexts at once.
 * The functions that take no object, like vmnl_net_address_make(), vmnl_net_error_as_string(), vmnl_net_version() or vmnl_net_clock_now(), can be called from any thread at once.
 * vmnl_net_allocator_set() is called before the other threads use the library.
 *
 * \par Example
 * \snippet{trimleft} example_socket_datagram_basics.c create_context
 *
 * \see \ref example_socket_datagram_basics.c, \ref example_context_advance.c
 * @{
 */

#ifndef VMNL_NET_CONTEXT_H
#define VMNL_NET_CONTEXT_H

#include <vmnl/net/attribute.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/error.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief Opaque context.
 * \attention A context **MUST** be used by one thread at a time, as it has no lock.
 */
typedef struct VmnlNetContext VmnlNetContext;

/**
 * \brief Creates a context.
 * \param error Error code of the call, nullable:
 * - #VMNL_NET_ENOMEM: memory allocation failure.
 * - #VMNL_NET_FSYSTEM: Windows cannot start its sockets.
 * \return Created context on success, NULL otherwise.
 */
VMNL_NET_API VMNL_NET_NODISCARD VmnlNetContext *vmnl_net_context_create(VmnlNetError *error);

/**
 * \brief Gets the time left before a context's next timer deadline, to use as the timeout of a wait.
 * \param context Context of the timers.
 * \param now Current time, from the clock given to vmnl_net_context_advance().
 * \return Number of nanoseconds left, 0 if the deadline passed, #VMNL_NET_CLOCK_INF if no timer is active or the next deadline is capped at #VMNL_NET_CLOCK_INF.
 */
VMNL_NET_API uint64_t vmnl_net_context_remaining(const VmnlNetContext *context, uint64_t now);

/**
 * \brief Calls the callbacks of the expired timers of a context.
 * \param context Context of the timers.
 * \param now Current time, like the one of vmnl_net_clock_now().
 * \remark Calls the timers in the order of their deadlines, once each, even a periodic timer that missed several deadlines.
 * A periodic timer is then rearmed, unless its callback stopped, started or destroyed it.
 * Timers started with the same deadline are called in the order of their starts.
 * A timer that an earlier callback stops or destroys is not called.
 * A timer started by a callback with a deadline already passed waits for the next call, so a callback cannot keep this call running.
 * \attention
 * - \p now **MUST** come from the same clock at every call, as the timeouts count from the last call.
 * - A program with a clock of its own **MUST** call this function before it starts its first timer, as a new context counts from vmnl_net_clock_now().
 * - A callback **MUST** not destroy \p context, as this call goes on with its timers after the callback.
 */
VMNL_NET_API void vmnl_net_context_advance(VmnlNetContext *context, uint64_t now);

/**
 * \brief Destroys a context.
 * \param context Context to destroy, nullable.
 * \remark Stops the timers still active in it. They stay valid and can be started in another context.
 */
VMNL_NET_API void vmnl_net_context_destroy(VmnlNetContext *context);

#ifdef __cplusplus
}
#endif

#endif /* !VMNL_NET_CONTEXT_H */

/** @} */
