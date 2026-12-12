#include "socket/system/socket_system_internal.h"

size_t vmnl_net_socket_system_receive_from(struct VmnlNetSocketSystem *netsock, const VmnlNetBufferView *views, size_t nviews, VmnlNetAddress *address, VmnlNetError *error)
{
    struct sockaddr_storage storage;
    DWORD nbytes = 0;
    int wsa_error;

    if (nviews == 0 || nviews > VMNL_NET_SOCKET_MAX_VIEWS) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return 0;
    }
    if (WSARecvFrom(netsock->handle, (LPWSABUF) views, (DWORD) nviews, &nbytes, &(DWORD) {0}, (address == NULL) ? NULL : (struct sockaddr *) &storage, (address == NULL) ? NULL : &(socklen_t) {sizeof storage}, NULL, NULL) == SOCKET_ERROR) {
        wsa_error = WSAGetLastError();
        if (netsock->type == SOCK_DGRAM && wsa_error == WSAECONNRESET) {
            vmnl_net_error_set(error, VMNL_NET_ECONNREFUSED);
        } else if (netsock->type == SOCK_DGRAM && wsa_error == WSAEINVAL) {
            vmnl_net_error_set(error, VMNL_NET_EAGAIN);
        } else if (wsa_error == WSAENOTCONN && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) != 0 && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED) == 0 && getsockopt(netsock->handle, SOL_SOCKET, SO_ERROR, (char *) &wsa_error, &(socklen_t) {sizeof wsa_error}) == 0) {
            vmnl_net_error_set(error, (wsa_error == 0) ? VMNL_NET_EAGAIN : vmnl_net_error_from_system(wsa_error));
        } else {
            vmnl_net_error_set(error, vmnl_net_error_from_system(wsa_error));
        }
        return 0;
    }
    if (address != NULL) {
        (void) vmnl_net_address_from_sockaddr(&storage, address);
    }
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return nbytes;
}
