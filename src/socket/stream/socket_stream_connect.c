#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_connect(VmnlNetSocketStream *netsock, const VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->connect(netsock, address, error);
}
