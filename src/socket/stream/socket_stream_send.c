#include "socket/stream/socket_stream_internal.h"

size_t vmnl_net_socket_stream_send(VmnlNetSocketStream *netsock, VmnlNetBuffer *buffer, VmnlNetError *error)
{
    VmnlNetBufferView views[VMNL_NET_SOCKET_MAX_VIEWS];
    size_t nviews = VMNL_NET_SOCKET_MAX_VIEWS;
    size_t nbytes;

    (void) vmnl_net_buffer_data(buffer, 0, views, &nviews);
    nbytes = vmnl_net_socket_stream_send_views(netsock, views, nviews, error);
    (void) vmnl_net_buffer_consume(buffer, nbytes, NULL);
    return nbytes;
}
