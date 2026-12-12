#include "allocator/allocator_internal.h"
#include "socket/stream/tcp/socket_stream_tcp_internal.h"

VmnlNetSocketStream *vmnl_net_socket_stream_tcp_create(const struct VmnlNetSocketStreamOps *ops, VmnlNetAddressVersion version, VmnlNetError *error)
{
    struct VmnlNetSocketStreamTcp *netsock = vmnl_net_allocator.allocate(sizeof *netsock);

    if (netsock == NULL) {
        vmnl_net_error_set(error, VMNL_NET_ENOMEM);
        return NULL;
    }
    if (vmnl_net_socket_system_open((version == VMNL_NET_ADDRESS_IPV4) ? AF_INET : AF_INET6, SOCK_STREAM, &netsock->socket, error) == false) {
        vmnl_net_allocator.deallocate(netsock);
        return NULL;
    }
    (void) vmnl_net_socket_system_set_no_delay(&netsock->socket, true, NULL);
    netsock->base.ops = ops;
    netsock->base.receive_limit = VMNL_NET_SOCKET_RECEIVE_LIMIT;
    return &netsock->base;
}
