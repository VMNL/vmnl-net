#include "socket/listener/tcp/socket_listener_tcp_internal.h"

static const struct VmnlNetSocketListenerOps vmnl_net_socket_listener_tcp_ops = {
    .create = vmnl_net_socket_listener_tcp_create,
    .handle = vmnl_net_socket_listener_tcp_handle,
    .local_address = vmnl_net_socket_listener_tcp_local_address,
    .listen = vmnl_net_socket_listener_tcp_listen,
    .accept = vmnl_net_socket_listener_tcp_accept,
    .wait_for = vmnl_net_socket_listener_tcp_wait_for,
    .destroy = vmnl_net_socket_listener_tcp_destroy,
};

static const struct VmnlNetSocketListenerOps *const vmnl_net_socket_listener_ops[] = {
    [VMNL_NET_SOCKET_LISTENER_TCP] = &vmnl_net_socket_listener_tcp_ops,
};

VmnlNetSocketListener *vmnl_net_socket_listener_create(VmnlNetSocketListenerType type, VmnlNetAddressVersion version, VmnlNetError *error)
{
    if (type >= sizeof vmnl_net_socket_listener_ops / sizeof vmnl_net_socket_listener_ops[0] || vmnl_net_socket_listener_ops[type] == NULL || (version != VMNL_NET_ADDRESS_IPV4 && version != VMNL_NET_ADDRESS_IPV6)) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return NULL;
    }
    return vmnl_net_socket_listener_ops[type]->create(vmnl_net_socket_listener_ops[type], version, error);
}
