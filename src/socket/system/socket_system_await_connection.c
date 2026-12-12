#include "socket/system/socket_system_internal.h"

bool vmnl_net_socket_system_await_connection(struct VmnlNetSocketSystem *netsock, uint64_t timeout, VmnlNetError *error)
{
    VmnlNetAddress address;
    VmnlNetError errcode;
    int pending_error = 0;

    if ((netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED) != 0) {
        vmnl_net_error_set(error, VMNL_NET_SUCCESS);
        return true;
    }
    if ((netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) == 0) {
        vmnl_net_error_set(error, VMNL_NET_ENOTCONN);
        return false;
    }
    if (vmnl_net_socket_system_wait_for(netsock, VMNL_NET_SOCKET_WRITABLE, timeout, &errcode) == 0) {
        vmnl_net_error_set(error, (errcode == VMNL_NET_ETIMEDOUT) ? VMNL_NET_EAGAIN : errcode);
        return false;
    }
    if (getsockopt(netsock->handle, SOL_SOCKET, SO_ERROR, (char *) &pending_error, &(socklen_t) {sizeof pending_error}) == -1) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return false;
    }
    if (pending_error != 0) {
        vmnl_net_error_set(error, vmnl_net_error_from_system(pending_error));
        return false;
    }
    if (vmnl_net_socket_system_peer_address(netsock, &address, &errcode) == false) {
        vmnl_net_error_set(error, (errcode == VMNL_NET_EINVAL) ? VMNL_NET_ENOTCONN : errcode);
        return false;
    }
    netsock->flags |= VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED;
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
