#include "socket/system/socket_system_internal.h"

void vmnl_net_socket_system_no_inheritance(struct VmnlNetSocketSystem *netsock)
{
    /* NOLINTNEXTLINE(performance-no-int-to-ptr) */
    (void) SetHandleInformation((HANDLE) netsock->handle, HANDLE_FLAG_INHERIT, 0);
}
