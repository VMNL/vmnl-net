#include "socket_datagram_tests.h"

DATAGRAM_FIXTURE_I(vmnl_net_socket_datagram_handle, types)

UTEST_I(vmnl_net_socket_datagram_handle, returns_system_socket, NTYPES)
{
    EXPECT_EQ(socket_option(vmnl_net_socket_datagram_handle(utest_fixture->netsock), SOL_SOCKET, SO_TYPE), SOCK_DGRAM);
}
