#include "allocator/allocator_internal.h"
#include "socket/stream/tcp/socket_stream_tcp_internal.h"

VmnlNetSocketStream *vmnl_net_socket_stream_tcp_accept(struct VmnlNetSocketSystem *listener, VmnlNetAddress *address, VmnlNetError *error)
{
    struct VmnlNetSocketStreamTcp *netsock = vmnl_net_allocator.allocate(sizeof *netsock);

    if (netsock == NULL) {
        vmnl_net_error_set(error, VMNL_NET_ENOMEM);
        return NULL;
    }
    if (vmnl_net_socket_system_accept(listener, &netsock->socket, address, error) == false) {
        vmnl_net_allocator.deallocate(netsock);
        return NULL;
    }
    (void) vmnl_net_socket_system_set_no_delay(&netsock->socket, true, NULL);
    netsock->base.ops = &vmnl_net_socket_stream_tcp_ops;
    netsock->base.receive_limit = VMNL_NET_SOCKET_RECEIVE_LIMIT;
    return &netsock->base;
}
