#include "socket_stream_tests.h"

CONTEXT_FIXTURE_I(vmnl_net_socket_stream_handle, types)

UTEST_I(vmnl_net_socket_stream_handle, returns_system_socket, NTYPES)
{
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(socket_option(vmnl_net_socket_stream_handle(netsock), SOL_SOCKET, SO_TYPE), SOCK_STREAM);
    vmnl_net_socket_stream_destroy(netsock);
}
