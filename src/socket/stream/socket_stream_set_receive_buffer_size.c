#include "error/error_internal.h"
#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_set_receive_buffer_size(VmnlNetSocketStream *netsock, size_t size, VmnlNetError *error)
{
    if (netsock->ops->set_receive_buffer_size == NULL) {
        vmnl_net_error_set(error, VMNL_NET_ENOTSUP);
        return false;
    }
    return netsock->ops->set_receive_buffer_size(netsock, size, error);
}
