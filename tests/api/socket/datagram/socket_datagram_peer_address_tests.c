#include "socket_datagram_tests.h"

DATAGRAM_PAIR_FIXTURE_I(vmnl_net_socket_datagram_peer_address, types)

UTEST_I(vmnl_net_socket_datagram_peer_address, gives_peer_after_connect, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_peer_address(utest_fixture->sender, &address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &utest_fixture->receiver_address));
}

UTEST_I(vmnl_net_socket_datagram_peer_address, gives_last_peer_after_second_connect, NTYPES)
{
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->sender_address, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_peer_address(utest_fixture->sender, &address, NULL));
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &utest_fixture->sender_address));
}

UTEST_I(vmnl_net_socket_datagram_peer_address, fails_when_not_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address = utest_fixture->receiver_address;

    EXPECT_FALSE(vmnl_net_socket_datagram_peer_address(utest_fixture->sender, &address, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &utest_fixture->receiver_address));
}

UTEST_I(vmnl_net_socket_datagram_peer_address, accepts_null_error, NTYPES)
{
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_peer_address(utest_fixture->sender, &address, NULL));
}
