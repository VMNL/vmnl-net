#include "../stream/socket_stream_tests.h"

LISTENER_FIXTURE_I(vmnl_net_socket_listener_local_address, types)

UTEST_I(vmnl_net_socket_listener_local_address, gives_port_chosen_at_listen, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;

    EXPECT_TRUE(vmnl_net_socket_listener_local_address(utest_fixture->listener, &address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_NE(address.port, VMNL_NET_ADDRESS_ANY_PORT);
    EXPECT_EQ(vmnl_net_address_version(&address), utest_fixture->type->version);
}

UTEST_I(vmnl_net_socket_listener_local_address, gives_wildcard_before_listen_except_on_windows, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *listener = create_listener(utest_fixture->type);
    VmnlNetAddress address;
    VmnlNetAddress unchanged;
    VmnlNetAddress wildcard;
    bool read;

    ASSERT_NE(listener, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, VMNL_NET_ADDRESS_ANY_PORT, &wildcard, NULL));
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, 9, &unchanged, NULL));
    address = unchanged;
    read = vmnl_net_socket_listener_local_address(listener, &address, &error);
    EXPECT_EQ(read, CURRENT_SYSTEM != SYSTEM_WINDOWS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_EINVAL : VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? &unchanged : &wildcard));
    vmnl_net_socket_listener_destroy(listener);
}

UTEST_I(vmnl_net_socket_listener_local_address, accepts_null_error, NTYPES)
{
    VmnlNetAddress address;

    EXPECT_TRUE(vmnl_net_socket_listener_local_address(utest_fixture->listener, &address, NULL));
}
