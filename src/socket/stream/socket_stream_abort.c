#include "socket/stream/socket_stream_internal.h"

void vmnl_net_socket_stream_abort(VmnlNetSocketStream *netsock)
{
    if (netsock == NULL) {
        return;
    }
    netsock->ops->abort(netsock);
}
