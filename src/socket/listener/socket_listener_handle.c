#include "socket/listener/socket_listener_internal.h"

VmnlNetHandle vmnl_net_socket_listener_handle(const VmnlNetSocketListener *netsock)
{
    return netsock->ops->handle(netsock);
}
