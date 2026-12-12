#include "socket/system/socket_system_internal.h"

#ifndef _WIN32
#include <poll.h>
#endif

#define VMNL_NET_SOCKET_SYSTEM_NANOSECONDS_PER_MILLISECOND (VMNL_NET_NANOSECONDS_PER_SECOND / VMNL_NET_MILLISECONDS_PER_SECOND)
#define VMNL_NET_SOCKET_SYSTEM_POLL_FAILURE                ((unsigned int) (POLLERR | POLLHUP | POLLNVAL))

static int vmnl_net_socket_system_poll(struct pollfd *pollfd, uint64_t left)
{
    uint64_t milliseconds = (left / VMNL_NET_SOCKET_SYSTEM_NANOSECONDS_PER_MILLISECOND) + (((left % VMNL_NET_SOCKET_SYSTEM_NANOSECONDS_PER_MILLISECOND) != 0) ? 1 : 0);
    int timeout = (milliseconds > INT_MAX) ? INT_MAX : (int) milliseconds;

#ifdef _WIN32
    return WSAPoll(pollfd, 1, timeout);
#else
    return poll(pollfd, 1, timeout);
#endif
}

/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters) */
VmnlNetSocketEvents vmnl_net_socket_system_wait_for(const struct VmnlNetSocketSystem *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error)
{
    struct pollfd pollfd = {.fd = netsock->handle, .events = (const short[]) {0, POLLIN, POLLOUT, POLLIN | POLLOUT}[events]};
    uint64_t start = vmnl_net_clock_now();
    uint64_t elapsed;
    int nfds;

    do {
        elapsed = vmnl_net_clock_elapsed(start);
        nfds = vmnl_net_socket_system_poll(&pollfd, (elapsed < timeout) ? timeout - elapsed : 0);
    } while ((nfds == -1 && vmnl_net_error_from_last_system() == VMNL_NET_EINTR) || (nfds == 0 && vmnl_net_clock_elapsed(start) < timeout));
    if (nfds == 0) {
        vmnl_net_error_set(error, VMNL_NET_ETIMEDOUT);
        return 0;
    }
    if (nfds == -1) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return 0;
    }
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    if (((unsigned int) pollfd.revents & VMNL_NET_SOCKET_SYSTEM_POLL_FAILURE) != 0) {
        return events;
    }
    return events & (((((unsigned int) pollfd.revents & POLLIN) != 0) ? VMNL_NET_SOCKET_READABLE : 0) | ((((unsigned int) pollfd.revents & POLLOUT) != 0) ? VMNL_NET_SOCKET_WRITABLE : 0));
}
