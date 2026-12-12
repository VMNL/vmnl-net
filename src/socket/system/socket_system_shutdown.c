#include "socket/system/socket_system_internal.h"

bool vmnl_net_socket_system_shutdown(struct VmnlNetSocketSystem *netsock, VmnlNetError *error)
{
    VmnlNetError code;

    if ((netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED) == 0) {
        vmnl_net_error_set(error, VMNL_NET_ENOTCONN);
        return false;
    }
    if (shutdown(netsock->handle, VMNL_NET_SOCKET_SYSTEM_SHUTDOWN_SEND) == 0) {
        vmnl_net_error_set(error, VMNL_NET_SUCCESS);
        return true;
    }
    code = vmnl_net_error_from_last_system();
    if (code == VMNL_NET_ECONNRESET || code == VMNL_NET_ECONNABORTED || code == VMNL_NET_ENOTCONN) {
        vmnl_net_error_set(error, VMNL_NET_SUCCESS);
        return true;
    }
    vmnl_net_error_set(error, code);
    return false;
}
