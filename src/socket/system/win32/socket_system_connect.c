#include "socket/system/socket_system_internal.h"

#include <mswsock.h>

bool vmnl_net_socket_system_connect(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, VmnlNetError *error)
{
    struct sockaddr_storage storage;
    socklen_t socklen;

    if (vmnl_net_address_as_sockaddr(address, netsock->family, &storage, &socklen) == false) {
        vmnl_net_error_set(error, VMNL_NET_EAFNOSUPPORT);
        return false;
    }
    if (connect(netsock->handle, (const struct sockaddr *) &storage, socklen) == 0) {
        netsock->flags |= VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED;
    } else if (WSAGetLastError() != WSAEWOULDBLOCK) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return false;
    }
    netsock->flags |= VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER;
    if (netsock->type == SOCK_DGRAM && WSAIoctl(netsock->handle, SIO_UDP_CONNRESET, &(int) {1}, sizeof(int), NULL, 0, &(DWORD) {0}, NULL, NULL) == SOCKET_ERROR) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return false;
    }
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
