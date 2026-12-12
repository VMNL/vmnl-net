#include "socket/listener/socket_listener_internal.h"

void vmnl_net_socket_listener_destroy(VmnlNetSocketListener *netsock)
{
    if (netsock == NULL) {
        return;
    }
    netsock->ops->destroy(netsock);
}
