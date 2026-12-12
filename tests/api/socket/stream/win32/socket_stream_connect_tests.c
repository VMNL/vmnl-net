#include "../socket_stream_tests.h"

CONTEXT_FIXTURE_I(vmnl_net_socket_stream_connect, types)

UTEST_I(vmnl_net_socket_stream_connect, fails_with_wildcard_address, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, 9, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_stream_connect(client, &address, NULL));
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, REFUSAL_TIMEOUT, &error), (VmnlNetSocketEvents) 0);
    EXPECT_TRUE(error == VMNL_NET_EADDRNOTAVAIL || error == VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(client);
}
