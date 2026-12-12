#include "socket/listener/socket_listener_internal.h"

bool vmnl_net_socket_listener_local_address(const VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->local_address(netsock, address, error);
}
