#include "socket/datagram/socket_datagram_internal.h"
#include "socket/socket_internal.h"

size_t vmnl_net_socket_datagram_receive(VmnlNetSocketDatagram *netsock, VmnlNetBuffer *buffer, VmnlNetError *error)
{
    VmnlNetBufferView views[VMNL_NET_SOCKET_MAX_VIEWS];
    size_t nviews = VMNL_NET_SOCKET_MAX_VIEWS;
    size_t nreceived;

    if (vmnl_net_socket_prepare(buffer, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, netsock->receive_limit, views, &nviews, error) == false) {
        return 0;
    }
    nreceived = vmnl_net_socket_datagram_receive_views(netsock, views, nviews, error);
    (void) vmnl_net_buffer_commit(buffer, nreceived, NULL);
    return nreceived;
}
