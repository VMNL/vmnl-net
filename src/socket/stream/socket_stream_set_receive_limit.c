#include "error/error_internal.h"
#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_set_receive_limit(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error)
{
    if (size == 0) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return false;
    }
    netsock->receive_limit = size;
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
