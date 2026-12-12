#ifdef __linux__
/* glibc declares accept4() only under this name, which the implementation reserves. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming) */
#define _GNU_SOURCE
#endif

#include "socket/system/socket_system_internal.h"

bool vmnl_net_socket_system_accept(struct VmnlNetSocketSystem *netsock, struct VmnlNetSocketSystem *peer, VmnlNetAddress *address, VmnlNetError *error)
{
    struct sockaddr_storage storage;
#ifdef __linux__
    struct VmnlNetSocketSystem sock = {.handle = accept4(netsock->handle, (struct sockaddr *) &storage, &(socklen_t) {sizeof storage}, SOCK_NONBLOCK | SOCK_CLOEXEC)};
#else
    struct VmnlNetSocketSystem sock = {.handle = accept(netsock->handle, (struct sockaddr *) &storage, &(socklen_t) {sizeof storage})};
#endif

    if (sock.handle == VMNL_NET_SOCKET_SYSTEM_INVALID) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return false;
    }
#ifndef SOCK_CLOEXEC
    vmnl_net_socket_system_no_inheritance(&sock);
#endif
    if (address != NULL) {
        (void) vmnl_net_address_from_sockaddr(&storage, address);
    }
    *peer = (struct VmnlNetSocketSystem) {
        .handle = sock.handle,
        .family = storage.ss_family,
        .type = netsock->type,
        .flags = VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER | VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED,
    };
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
