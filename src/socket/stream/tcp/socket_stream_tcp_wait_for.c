#include "socket/stream/tcp/socket_stream_tcp_internal.h"

VmnlNetSocketEvents vmnl_net_socket_stream_tcp_wait_for(VmnlNetSocketStream *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error)
{
    struct VmnlNetSocketSystem *sock = &((struct VmnlNetSocketStreamTcp *) netsock)->socket;

    if (events == VMNL_NET_SOCKET_STREAM_CONNECTED) {
        return (vmnl_net_socket_system_await_connection(sock, timeout, error) == true) ? VMNL_NET_SOCKET_STREAM_CONNECTED : 0;
    }
    return vmnl_net_socket_system_wait_for(sock, events, timeout, error);
}
