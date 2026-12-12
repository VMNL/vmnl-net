#include "socket/listener/socket_listener_internal.h"

bool vmnl_net_socket_listener_listen(VmnlNetSocketListener *netsock, const VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->listen(netsock, address, error);
}
