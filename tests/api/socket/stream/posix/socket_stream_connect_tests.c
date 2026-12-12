#include "../socket_stream_tests.h"

CONTEXT_FIXTURE_I(vmnl_net_socket_stream_connect, types)

UTEST_I(vmnl_net_socket_stream_connect, reaches_host_with_wildcard_address, NTYPES)
{
    VmnlNetSocketListener *listener = create_listener(utest_fixture->type);
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(listener, NULL);
    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_listen(listener, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_local_address(listener, &address, NULL));
    EXPECT_TRUE(connect_waiting(client, &address));
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_socket_listener_destroy(listener);
}
