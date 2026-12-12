#include "socket/stream/tcp/socket_stream_tcp_internal.h"

const struct VmnlNetSocketStreamOps vmnl_net_socket_stream_tcp_ops = {
    .create = vmnl_net_socket_stream_tcp_create,
    .handle = vmnl_net_socket_stream_tcp_handle,
    .local_address = vmnl_net_socket_stream_tcp_local_address,
    .peer_address = vmnl_net_socket_stream_tcp_peer_address,
    .set_no_delay = vmnl_net_socket_stream_tcp_set_no_delay,
    .set_keep_alive = vmnl_net_socket_stream_tcp_set_keep_alive,
    .set_receive_buffer_size = vmnl_net_socket_stream_tcp_set_receive_buffer_size,
    .set_send_buffer_size = vmnl_net_socket_stream_tcp_set_send_buffer_size,
    .connect = vmnl_net_socket_stream_tcp_connect,
    .wait_for = vmnl_net_socket_stream_tcp_wait_for,
    .send = vmnl_net_socket_stream_tcp_send,
    .receive = vmnl_net_socket_stream_tcp_receive,
    .shutdown = vmnl_net_socket_stream_tcp_shutdown,
    .abort = vmnl_net_socket_stream_tcp_abort,
    .destroy = vmnl_net_socket_stream_tcp_destroy,
};

static const struct VmnlNetSocketStreamOps *const vmnl_net_socket_stream_ops[] = {
    [VMNL_NET_SOCKET_STREAM_TCP] = &vmnl_net_socket_stream_tcp_ops,
};

VmnlNetSocketStream *vmnl_net_socket_stream_create(VmnlNetSocketStreamType type, VmnlNetAddressVersion version, VmnlNetError *error)
{
    if (type >= sizeof vmnl_net_socket_stream_ops / sizeof vmnl_net_socket_stream_ops[0] || vmnl_net_socket_stream_ops[type] == NULL || (version != VMNL_NET_ADDRESS_IPV4 && version != VMNL_NET_ADDRESS_IPV6)) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return NULL;
    }
    return vmnl_net_socket_stream_ops[type]->create(vmnl_net_socket_stream_ops[type], version, error);
}
