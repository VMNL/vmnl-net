#include "socket/datagram/socket_datagram_internal.h"

bool vmnl_net_socket_datagram_peer_address(const VmnlNetSocketDatagram *netsock, VmnlNetAddress *address, VmnlNetError *error)
{
    return netsock->ops->peer_address(netsock, address, error);
}
