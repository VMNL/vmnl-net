#include "socket/system/socket_system_internal.h"

size_t vmnl_net_socket_system_send_to(struct VmnlNetSocketSystem *netsock, const VmnlNetAddress *address, const VmnlNetBufferView *views, size_t nviews, VmnlNetError *error)
{
    struct sockaddr_storage storage;
    /* NOLINTNEXTLINE(readability-redundant-parentheses) */
    struct msghdr message = {.msg_iov = (struct iovec *) views, .msg_iovlen = (__typeof__(message.msg_iovlen)) nviews};
    ssize_t nbytes;
    VmnlNetError code;

    if (nviews == 0 || nviews > VMNL_NET_SOCKET_MAX_VIEWS) {
        vmnl_net_error_set(error, VMNL_NET_EINVAL);
        return 0;
    }
    if (address != NULL) {
        if ((netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) != 0) {
            vmnl_net_error_set(error, VMNL_NET_EISCONN);
            return 0;
        }
        if (vmnl_net_address_as_sockaddr(address, netsock->family, &storage, &message.msg_namelen) == false) {
            vmnl_net_error_set(error, VMNL_NET_EAFNOSUPPORT);
            return 0;
        }
        message.msg_name = &storage;
    }
    nbytes = sendmsg(netsock->handle, &message, MSG_NOSIGNAL);
    if (nbytes == -1) {
        code = vmnl_net_error_from_last_system();
        vmnl_net_error_set(error, (code == VMNL_NET_ENOTCONN && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_HAS_PEER) != 0 && (netsock->flags & VMNL_NET_SOCKET_SYSTEM_FLAG_CONNECTED) == 0) ? VMNL_NET_EAGAIN : code);
        return 0;
    }
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return (size_t) nbytes;
}
