#include "socket/listener/socket_listener_internal.h"

VmnlNetSocketStream *vmnl_net_socket_listener_accept(VmnlNetSocketListener *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->accept(netsock, address, error);
}
