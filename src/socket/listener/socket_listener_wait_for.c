#include "error/error_internal.h"
#include "socket/listener/socket_listener_internal.h"

VmnlNetSocketEvents vmnl_net_socket_listener_wait_for(const VmnlNetSocketListener *netsock, VmnlNetSocketEvents events, uint64_t timeout, VmnlNetError *error)
{
    if (events == 0 || (events & ~VMNL_NET_SOCKET_READABLE) != 0) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return 0;
    }
    return netsock->ops->wait_for(netsock, events, timeout, error);
}
