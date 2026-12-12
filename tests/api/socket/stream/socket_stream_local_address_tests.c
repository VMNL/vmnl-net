#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_local_address, types)

UTEST_I(vmnl_net_socket_stream_local_address, gives_wildcard_before_connection_except_on_windows, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetAddress address;
    VmnlNetAddress unchanged;
    VmnlNetAddress wildcard;
    bool read;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, VMNL_NET_ADDRESS_ANY_PORT, &wildcard, NULL));
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, 9, &unchanged, NULL));
    address = unchanged;
    read = vmnl_net_socket_stream_local_address(netsock, &address, &error);
    EXPECT_EQ(read, CURRENT_SYSTEM != SYSTEM_WINDOWS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_EINVAL : VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? &unchanged : &wildcard));
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_local_address, gives_port_chosen_at_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetAddress loopback;

    EXPECT_TRUE(vmnl_net_socket_stream_local_address(utest_fixture->client, &address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_NE(address.port, VMNL_NET_ADDRESS_ANY_PORT);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, address.port, &loopback, NULL));
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &loopback));
}

UTEST_I(vmnl_net_socket_stream_local_address, gives_listener_address_on_accepted_socket, NTYPES)
{
    VmnlNetAddress address;

    EXPECT_TRUE(vmnl_net_socket_stream_local_address(utest_fixture->server, &address, NULL));
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &utest_fixture->address));
}

UTEST_I(vmnl_net_socket_stream_local_address, accepts_null_error, NTYPES)
{
    VmnlNetAddress address;

    EXPECT_TRUE(vmnl_net_socket_stream_local_address(utest_fixture->client, &address, NULL));
}
