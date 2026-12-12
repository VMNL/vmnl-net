#include "socket_datagram_tests.h"

static uint8_t large[VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1];

static VmnlNetBufferView max_views[VMNL_NET_SOCKET_MAX_VIEWS + 1];

DATAGRAM_PAIR_FIXTURE_I(vmnl_net_socket_datagram_send_views, types)

UTEST_I(vmnl_net_socket_datagram_send_views, sends_datagram_to_peer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[5] = {'h', 'e', 'l', 'l', 'o'};

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 5}, 1, &error), (size_t) 5);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hello"));
}

UTEST_I(vmnl_net_socket_datagram_send_views, sends_views_as_one_datagram, NTYPES)
{
    uint8_t bytes[5] = {'h', 'e', 'l', 'l', 'o'};
    VmnlNetBufferView views[2] = {{.data = bytes, .size = 3}, {.data = bytes + 3, .size = 2}};

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, views, 2, NULL), (size_t) 5);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hello"));
}

UTEST_I(vmnl_net_socket_datagram_send_views, sends_empty_datagram, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[1] = {0};

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 0}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, ""));
}

UTEST_I(vmnl_net_socket_datagram_send_views, fails_without_peer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
}

UTEST_I(vmnl_net_socket_datagram_send_views, fails_above_max_size_over_ipv4_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    bool ipv6 = utest_fixture->type->version == VMNL_NET_ADDRESS_IPV6;

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = large, .size = VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1}, 1, &error), (ipv6 == true) ? (size_t) VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1 : 0);
    EXPECT_EQ(error, (ipv6 == true) ? VMNL_NET_SUCCESS : VMNL_NET_EMSGSIZE);
}

UTEST_I(vmnl_net_socket_datagram_send_views, gives_refusal_on_posix_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketDatagram *closed = create(utest_fixture->type);
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(closed, NULL);
    ASSERT_TRUE(bind_loopback(closed, utest_fixture->type, &address));
    vmnl_net_socket_datagram_destroy(closed);
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &address, NULL));
    ASSERT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, NULL), (size_t) 2);
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->sender, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? (size_t) 2 : 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_SUCCESS : VMNL_NET_ECONNREFUSED);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNREFUSED : VMNL_NET_EAGAIN);
}

UTEST_I(vmnl_net_socket_datagram_send_views, rejects_zero_views, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 0, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_datagram_send_views, accepts_null_error, NTYPES)
{
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, NULL), (size_t) 2);
}

UTEST_I(vmnl_net_socket_datagram_send_views, sends_max_views, NTYPES)
{
    uint8_t byte = 'x';

    views_on_byte(max_views, VMNL_NET_SOCKET_MAX_VIEWS, &byte);
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, max_views, VMNL_NET_SOCKET_MAX_VIEWS, NULL), (size_t) VMNL_NET_SOCKET_MAX_VIEWS);
}

UTEST_I(vmnl_net_socket_datagram_send_views, fails_with_more_views_than_max, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t byte = 'x';

    views_on_byte(max_views, VMNL_NET_SOCKET_MAX_VIEWS + 1, &byte);
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, max_views, VMNL_NET_SOCKET_MAX_VIEWS + 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}
