#include "socket/stream/socket_stream_internal.h"

size_t vmnl_net_socket_stream_send_views(VmnlNetSocketStream *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error)
{
    return netsock->ops->send(netsock, views, nviews, error);
}
