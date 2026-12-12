#include "socket/datagram/socket_datagram_internal.h"

size_t vmnl_net_socket_datagram_send_to(VmnlNetSocketDatagram *netsock, const VmnlNetAddress *address, VmnlNetBuffer *buffer, VmnlNetError *error)
{
    VmnlNetBufferView views[VMNL_NET_SOCKET_MAX_VIEWS];
    size_t nviews = VMNL_NET_SOCKET_MAX_VIEWS;
    size_t nbytes;

    (void) vmnl_net_buffer_data(buffer, 0, views, &nviews);
    nbytes = vmnl_net_socket_datagram_send_to_views(netsock, address, views, nviews, error);
    (void) vmnl_net_buffer_consume(buffer, nbytes, NULL);
    return nbytes;
}
