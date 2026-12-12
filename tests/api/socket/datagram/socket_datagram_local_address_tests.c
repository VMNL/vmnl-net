#include "socket_datagram_tests.h"

DATAGRAM_FIXTURE_I(vmnl_net_socket_datagram_local_address, types)

UTEST_I(vmnl_net_socket_datagram_local_address, returns_bound_address, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress bound;
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &bound, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_bind(utest_fixture->netsock, &bound, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_local_address(utest_fixture->netsock, &address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(memcmp(address.ip, bound.ip, sizeof address.ip), 0);
    EXPECT_NE(address.port, 0);
}

UTEST_I(vmnl_net_socket_datagram_local_address, gives_port_after_first_send, NTYPES)
{
    VmnlNetAddress peer;
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, 9, &peer, NULL));
    ASSERT_TRUE(send_to(utest_fixture->netsock, &peer, "hi"));
    EXPECT_TRUE(vmnl_net_socket_datagram_local_address(utest_fixture->netsock, &address, NULL));
    EXPECT_NE(address.port, VMNL_NET_ADDRESS_ANY_PORT);
}

UTEST_I(vmnl_net_socket_datagram_local_address, accepts_null_error, NTYPES)
{
    VmnlNetAddress address;

    ASSERT_TRUE(bind_loopback(utest_fixture->netsock, utest_fixture->type, &address));
    EXPECT_TRUE(vmnl_net_socket_datagram_local_address(utest_fixture->netsock, &address, NULL));
}

UTEST_I(vmnl_net_socket_datagram_local_address, gives_wildcard_when_unbound_except_on_windows, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetAddress unchanged;
    VmnlNetAddress wildcard;
    bool read;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, VMNL_NET_ADDRESS_ANY_PORT, &wildcard, NULL));
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, 9, &unchanged, NULL));
    address = unchanged;
    read = vmnl_net_socket_datagram_local_address(utest_fixture->netsock, &address, &error);
    EXPECT_EQ(read, CURRENT_SYSTEM != SYSTEM_WINDOWS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_EINVAL : VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? &unchanged : &wildcard));
}

UTEST_I(vmnl_net_socket_datagram_local_address, gives_port_after_bind_to_wildcard, NTYPES)
{
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_bind(utest_fixture->netsock, &address, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_local_address(utest_fixture->netsock, &address, NULL));
    EXPECT_NE(address.port, VMNL_NET_ADDRESS_ANY_PORT);
}
