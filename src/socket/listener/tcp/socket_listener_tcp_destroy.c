#include "allocator/allocator_internal.h"
#include "socket/listener/tcp/socket_listener_tcp_internal.h"

void vmnl_net_socket_listener_tcp_destroy(VmnlNetSocketListener *netsock)
{
    vmnl_net_socket_system_close(&((struct VmnlNetSocketListenerTcp *) netsock)->socket);
    vmnl_net_allocator.deallocate(netsock);
}
