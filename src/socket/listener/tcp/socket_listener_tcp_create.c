#include "allocator/allocator_internal.h"
#include "socket/listener/tcp/socket_listener_tcp_internal.h"

VmnlNetSocketListener *vmnl_net_socket_listener_tcp_create(const struct VmnlNetSocketListenerOps *ops, VmnlNetAddressVersion version, VmnlNetError *error)
{
    struct VmnlNetSocketListenerTcp *netsock = vmnl_net_allocator.allocate(sizeof *netsock);

    if (netsock == NULL) {
        vmnl_net_error_set(error, VMNL_NET_ENOMEM);
        return NULL;
    }
    if (vmnl_net_socket_system_open((version == VMNL_NET_ADDRESS_IPV4) ? AF_INET : AF_INET6, SOCK_STREAM, &netsock->socket, error) == false) {
        vmnl_net_allocator.deallocate(netsock);
        return NULL;
    }
    if (vmnl_net_socket_system_reuse_address(&netsock->socket, error) == false) {
        vmnl_net_socket_system_close(&netsock->socket);
        vmnl_net_allocator.deallocate(netsock);
        return NULL;
    }
    netsock->base.ops = ops;
    return &netsock->base;
}
