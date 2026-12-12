#include "socket/stream/socket_stream_internal.h"

VmnlNetHandle vmnl_net_socket_stream_handle(const VmnlNetSocketStream *netsock)
{
    return netsock->ops->handle(netsock);
}
