#include "socket/system/socket_system_internal.h"

#include <errno.h>

bool vmnl_net_socket_system_connect(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, VmnlNetError *error)
{
    struct sockaddr_storage storage;
    socklen_t socklen;

    if (netsock->type == SOCK_STREAM && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED) != 0) {
        vmnl_net_error_set(error, VMNL_NET_EISCONN);
        return false;
    }
    if (vmnl_net_address_as_sockaddr(address, netsock->family, &storage, &socklen) == false) {
        vmnl_net_error_set(error, VMNL_NET_EAFNOSUPPORT);
        return false;
    }
    switch (connect(netsock->handle, (const struct sockaddr *) &storage, socklen)) {
        case 0: {
            netsock->flags |= VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED;
            if ((netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) != 0 && netsock->type == SOCK_STREAM) {
                vmnl_net_error_set(error, VMNL_NET_EISCONN);
                return false;
            }
            break;
        }
        default: {
            if (errno != EINPROGRESS) {
                vmnl_net_error_set(error, vmnl_net_error_from_last_system());
                return false;
            }
        }
    }
    netsock->flags |= VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER;
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
