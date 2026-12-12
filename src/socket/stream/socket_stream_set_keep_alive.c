#include "error/error_internal.h"
#include "socket/stream/socket_stream_internal.h"

bool vmnl_net_socket_stream_set_keep_alive(VmnlNetSocketStream *netsock, bool enabled, VmnlNetError *error)
{
    if (netsock->ops->set_keep_alive == NULL) {
        vmnl_net_error_set(error, VMNL_NET_ENOTSUP);
        return false;
    }
    return netsock->ops->set_keep_alive(netsock, enabled, error);
}
