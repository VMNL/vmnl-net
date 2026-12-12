#include "socket_datagram_tests.h"

DATAGRAM_FIXTURE_I(vmnl_net_socket_datagram_set_broadcast, types)

UTEST_I(vmnl_net_socket_datagram_set_broadcast, allows_broadcast_address, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_address_make("255.255.255.255", 9, &address, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_set_broadcast(utest_fixture->netsock, true, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->netsock, &address, NULL));
}

UTEST_I(vmnl_net_socket_datagram_set_broadcast, forbids_broadcast_after_disable_on_posix, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};
    bool connected;

    ASSERT_TRUE(vmnl_net_address_make("255.255.255.255", 9, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_set_broadcast(utest_fixture->netsock, true, NULL));
    EXPECT_TRUE(vmnl_net_socket_datagram_set_broadcast(utest_fixture->netsock, false, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    connected = vmnl_net_socket_datagram_connect(utest_fixture->netsock, &address, &error);
    EXPECT_EQ(connected, CURRENT_SYSTEM != SYSTEM_LINUX);
    if (connected == true) {
        EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->netsock, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? (size_t) 2 : 0);
    }
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_SUCCESS : VMNL_NET_EACCES);
}

UTEST_I(vmnl_net_socket_datagram_set_broadcast, keeps_sending_to_connected_broadcast_after_disable_on_windows_and_ipv4_linux, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};
    bool refused = CURRENT_SYSTEM == SYSTEM_MACOS || (CURRENT_SYSTEM == SYSTEM_LINUX && utest_fixture->type->version == VMNL_NET_ADDRESS_IPV6);

    ASSERT_TRUE(vmnl_net_address_make("255.255.255.255", 9, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_set_broadcast(utest_fixture->netsock, true, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->netsock, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_datagram_set_broadcast(utest_fixture->netsock, false, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->netsock, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (refused == true) ? (size_t) 0 : 2);
    EXPECT_EQ(error, (refused == true) ? VMNL_NET_EACCES : VMNL_NET_SUCCESS);
}

UTEST(vmnl_net_socket_datagram_set_broadcast, fails_as_unsupported)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketDatagram netsock = {.ops = &unsupported_ops};

    EXPECT_FALSE(vmnl_net_socket_datagram_set_broadcast(&netsock, true, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTSUP);
}

UTEST_I(vmnl_net_socket_datagram_set_broadcast, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(vmnl_net_socket_datagram_set_broadcast(utest_fixture->netsock, true, NULL));
}
