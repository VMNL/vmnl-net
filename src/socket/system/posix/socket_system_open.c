#ifdef __APPLE__
#define _DARWIN_C_SOURCE
#endif

#include "socket/system/socket_system_internal.h"

#ifndef SOCK_NONBLOCK
#define VMNL_NET_SOCKET_SYSTEM_NONBLOCK 0
#else
#define VMNL_NET_SOCKET_SYSTEM_NONBLOCK ((unsigned int) SOCK_NONBLOCK)
#endif

#ifndef SOCK_CLOEXEC
#define VMNL_NET_SOCKET_SYSTEM_CLOEXEC 0
#else
#define VMNL_NET_SOCKET_SYSTEM_CLOEXEC ((unsigned int) SOCK_CLOEXEC)
#endif

bool vmnl_net_socket_system_open(int family, int type, struct VmnlNetSocketSystem *netsock, VmnlNetError *error)
{
    struct VmnlNetSocketSystem sock = {.handle = socket(family, (int) ((unsigned int) type | VMNL_NET_SOCKET_SYSTEM_NONBLOCK | VMNL_NET_SOCKET_SYSTEM_CLOEXEC), 0), .family = family, .type = type};

    if (sock.handle == VMNL_NET_SOCKET_SYSTEM_INVALID) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        return false;
    }
#ifndef SOCK_NONBLOCK
    (void) vmnl_net_socket_system_non_blocking(&sock);
#endif
#ifndef SOCK_CLOEXEC
    vmnl_net_socket_system_no_inheritance(&sock);
#endif
    if (family == AF_INET6 && vmnl_net_socket_system_set_option(&sock, IPPROTO_IPV6, IPV6_V6ONLY, (int) false, error) == false) {
        vmnl_net_socket_system_close(&sock);
        return false;
    }
#ifdef __APPLE__
    if (type == SOCK_DGRAM && vmnl_net_socket_system_set_option(&sock, SOL_SOCKET, SO_SNDBUF, VMNL_NET_SOCKET_SYSTEM_MACOS_SEND_BUFFER_SIZE, error) == false) {
        vmnl_net_socket_system_close(&sock);
        return false;
    }
    if (type == SOCK_STREAM && setsockopt(sock.handle, SOL_SOCKET, SO_NP_EXTENSIONS, &(struct so_np_extensions) {.npx_flags = SONPX_SETOPTSHUT, .npx_mask = SONPX_SETOPTSHUT}, sizeof(struct so_np_extensions)) == -1) {
        vmnl_net_error_set(error, vmnl_net_error_from_last_system());
        vmnl_net_socket_system_close(&sock);
        return false;
    }
#endif
    *netsock = sock;
    vmnl_net_error_set(error, VMNL_NET_SUCCESS);
    return true;
}
