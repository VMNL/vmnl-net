#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_local_address(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->local_address(netsock, address, error);
}
