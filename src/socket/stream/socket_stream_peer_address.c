#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_peer_address(const VmnlNetSocketStream *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->peer_address(netsock, address, error);
}
