#include "socket/system/socket_system_internal.h"

bool vmnl_net_socket_system_set_option(struct VmnlNetSocketSystem *netsock, int level, int name, int value, VmnlNetError *error)
{
    if (setsockopt(netsock->handle, level, name, (const char *) &value, sizeof value) == -1) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return false;
    }
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
