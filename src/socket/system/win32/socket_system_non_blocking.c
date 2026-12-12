#include "socket/system/socket_system_internal.h"

bool vmnl_net_socket_system_non_blocking(struct VmnlNetSocketSystem *netsock)
{
    return ioctlsocket(netsock->handle, FIONBIO, &(u_long) {1}) != SOCKET_ERROR;
}
