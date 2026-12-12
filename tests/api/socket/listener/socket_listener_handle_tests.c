#include "../stream/socket_stream_tests.h"

LISTENER_FIXTURE_I(vmnl_net_socket_listener_handle, types)

UTEST_I(vmnl_net_socket_listener_handle, returns_system_socket, NTYPES)
{
    EXPECT_EQ(socket_option(vmnl_net_socket_listener_handle(utest_fixture->listener), SOL_SOCKET, SO_TYPE), SOCK_STREAM);
}
