#include "allocator/allocator_internal.h"
#include "socket/stream/tcp/socket_stream_tcp_internal.h"

void vmnl_net_socket_stream_tcp_destroy(VmnlNetSocketStream *netsock)
{
    vmnl_net_socket_system_close(&((struct VmnlNetSocketStreamTcp *) netsock)->socket);
    vmnl_net_allocator.deallocate(netsock);
}
