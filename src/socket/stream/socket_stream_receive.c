#include "socket/socket_internal.h"
#include "socket/stream/socket_stream_internal.h"

size_t vmnl_net_socket_stream_receive(VmnlNetSocketStream *netsock, VmnlNetBuffer *buffer, VmnlNetError *error)
{
    VmnlNetBufferView views[VMNL_NET_SOCKET_MAX_VIEWS];
    size_t nviews = VMNL_NET_SOCKET_MAX_VIEWS;
    size_t nbytes = VMNL_NET_SOCKET_ANY_SPACE;

    if (vmnl_net_buffer_size(buffer) == vmnl_net_buffer_capacity(buffer)) {
        nbytes = VMNL_NET_SOCKET_RECEIVE_ALLOCATION;
    }
    if (vmnl_net_socket_prepare(buffer, nbytes, VMNL_NET_SOCKET_ANY_SPACE, netsock->receive_limit, views, &nviews, error) == false) {
        return 0;
    }
    nbytes = vmnl_net_socket_stream_receive_views(netsock, views, nviews, error);
    (void) vmnl_net_buffer_commit(buffer, nbytes, NULL);
    return nbytes;
}
