#include "socket/system/socket_system_internal.h"

size_t vmnl_net_socket_system_send_to(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error)
{
    struct sockaddr_storage storage;
    socklen_t socklen = 0;
    const struct sockaddr *recipient = NULL;
    DWORD nbytes = 0;
    int wsa_error;

    if (nviews == 0 || nviews > VMNL_NET_SOCKET_MAX_VIEWS) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return 0;
    }
    if (address != NULL) {
        if ((netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) != 0) {
            vmnl_net_error_set(error, VMNL_NET_EISCONN);
            return 0;
        }
        if (vmnl_net_address_as_sockaddr(address, netsock->family, &storage, &socklen) == false) {
            vmnl_net_error_set(error, VMNL_NET_EAFNOSUPPORT);
            return 0;
        }
        recipient = (const struct sockaddr *) &storage;
    }
    if (WSASendTo(netsock->handle, (LPWSABUF) views, (DWORD) nviews, &nbytes, 0, recipient, socklen, NULL, NULL) == SOCKET_ERROR) {
        wsa_error = WSAGetLastError();
        if (netsock->type == SOCK_DGRAM && wsa_error == WSAECONNRESET) {
            vmnl_net_error_set(error, VMNL_NET_ECONNREFUSED);
        } else if (wsa_error == WSAENOTCONN && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) != 0 && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED) == 0 && getsockopt(netsock->handle, SOL_SOCKET, SO_ERROR, (char *) &wsa_error, &(socklen_t) {sizeof wsa_error}) == 0) {
            vmnl_net_error_set(error, (wsa_error == 0) ? VMNL_NET_EAGAIN : vmnl_net_error_from_system(wsa_error));
        } else {
            vmnl_net_error_set(error, vmnl_net_error_from_system(wsa_error));
        }
        return 0;
    }
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return nbytes;
}
