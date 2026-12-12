#include "socket/system/socket_system_internal.h"

void vmnl_net_socket_system_abort(struct VmnlNetSocketSystem *netsock)
{
    (void) setsockopt(netsock->handle, SOL_SOCKET, SO_LINGER, (const char *) &(struct linger) {.l_onoff = 1}, sizeof(struct linger));
    vmnl_net_socket_system_close(netsock);
}
