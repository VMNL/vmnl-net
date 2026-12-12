#include "error/error_internal.h"
#include "socket/datagram/socket_datagram_internal.h"

bool vmnl_net_socket_datagram_set_receive_limit(VmnlNetSocketDatagram *netsock, size_t size, VmnlNetError *error)
{
    if (size == 0) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return false;
    }
    netsock->receive_limit = (size < VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE) ? VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE : size;
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
