#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_shutdown(VmnlNetSocketStream *netsock, VmnlNetError *error)
{
    return netsock->ops->shutdown(netsock, error);
}
