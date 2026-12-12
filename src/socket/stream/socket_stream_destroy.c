#include "socket/stream/socket_stream_internal.h"

void vmnl_net_socket_stream_destroy(VmnlNetSocketStream *netsock)
{
    if (netsock == NULL) {
        return;
    }
    netsock->ops->destroy(netsock);
}
