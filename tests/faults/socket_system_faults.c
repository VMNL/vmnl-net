#include "faults/socket_system_faults.h"

#include <errno.h>
#include <poll.h>
#include <stdbool.h>
#include <sys/socket.h>

struct SystemFault setsockopt_fault;
struct SystemFault getsockopt_fault;
struct SystemFault getsockname_fault;
struct SystemFault getpeername_fault;
struct SystemFault listen_fault;
struct SystemFault poll_fault;
struct SystemFault shutdown_fault;
struct SystemFault sendmsg_fault;

int __real_setsockopt(int descriptor, int level, int name, const void *value, socklen_t length);
int __real_getsockopt(int descriptor, int level, int name, void *value, socklen_t *length);
int __real_getsockname(int descriptor, struct sockaddr *address, socklen_t *length);
int __real_getpeername(int descriptor, struct sockaddr *address, socklen_t *length);
int __real_listen(int descriptor, int backlog);
int __real_poll(struct pollfd *descriptors, nfds_t ndescriptors, int timeout);
int __real_shutdown(int descriptor, int how);
ssize_t __real_sendmsg(int descriptor, const struct msghdr *message, int flags);

int __wrap_setsockopt(int descriptor, int level, int name, const void *value, socklen_t length);
int __wrap_getsockopt(int descriptor, int level, int name, void *value, socklen_t *length);
int __wrap_getsockname(int descriptor, struct sockaddr *address, socklen_t *length);
int __wrap_getpeername(int descriptor, struct sockaddr *address, socklen_t *length);
int __wrap_listen(int descriptor, int backlog);
int __wrap_poll(struct pollfd *descriptors, nfds_t ndescriptors, int timeout);
int __wrap_shutdown(int descriptor, int how);
ssize_t __wrap_sendmsg(int descriptor, const struct msghdr *message, int flags);

static bool strikes(struct SystemFault *fault)
{
    fault->ncalls++;
    if (fault->nfailures == 0) {
        return false;
    }
    if (fault->skip > 0) {
        fault->skip--;
        return false;
    }
    fault->nfailures--;
    errno = fault->error;
    return true;
}

int __wrap_setsockopt(int descriptor, int level, int name, const void *value, socklen_t length)
{
    return (strikes(&setsockopt_fault) == true) ? setsockopt_fault.result : __real_setsockopt(descriptor, level, name, value, length);
}

int __wrap_getsockopt(int descriptor, int level, int name, void *value, socklen_t *length)
{
    return (strikes(&getsockopt_fault) == true) ? getsockopt_fault.result : __real_getsockopt(descriptor, level, name, value, length);
}

int __wrap_getsockname(int descriptor, struct sockaddr *address, socklen_t *length)
{
    return (strikes(&getsockname_fault) == true) ? getsockname_fault.result : __real_getsockname(descriptor, address, length);
}

int __wrap_getpeername(int descriptor, struct sockaddr *address, socklen_t *length)
{
    return (strikes(&getpeername_fault) == true) ? getpeername_fault.result : __real_getpeername(descriptor, address, length);
}

int __wrap_listen(int descriptor, int backlog)
{
    return (strikes(&listen_fault) == true) ? listen_fault.result : __real_listen(descriptor, backlog);
}

int __wrap_poll(struct pollfd *descriptors, nfds_t ndescriptors, int timeout)
{
    return (strikes(&poll_fault) == true) ? poll_fault.result : __real_poll(descriptors, ndescriptors, timeout);
}

int __wrap_shutdown(int descriptor, int how)
{
    return (strikes(&shutdown_fault) == true) ? shutdown_fault.result : __real_shutdown(descriptor, how);
}

ssize_t __wrap_sendmsg(int descriptor, const struct msghdr *message, int flags)
{
    return (strikes(&sendmsg_fault) == true) ? sendmsg_fault.result : __real_sendmsg(descriptor, message, flags);
}
