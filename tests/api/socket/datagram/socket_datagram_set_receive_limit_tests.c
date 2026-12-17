#include "socket_datagram_tests.h"

DATAGRAM_PAIR_FIXTURE_I(vmnl_net_socket_datagram_set_receive_limit, types)

UTEST_I(vmnl_net_socket_datagram_set_receive_limit, sets_receive_limit, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "a"));
    EXPECT_TRUE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive(utest_fixture->receiver, buffer, NULL), (size_t) 2);
    EXPECT_TRUE(data_equals(buffer, "ahi"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_set_receive_limit, raises_size_to_max_size, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    EXPECT_TRUE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, 1, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive(utest_fixture->receiver, buffer, NULL), (size_t) 2);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_set_receive_limit, keeps_receive_into_views_unlimited, NTYPES)
{
    static uint8_t bytes[VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1];
    bool ipv6 = utest_fixture->type->version == VMNL_NET_ADDRESS_IPV6;
    VmnlNetBufferView view = {.data = bytes, .size = (ipv6 == true) ? VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1 : VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE};
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, NULL));
    ASSERT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &view, 1, NULL), (size_t) view.size);
    EXPECT_EQ(receive_waiting(utest_fixture->receiver, &view, 1, NULL), (size_t) view.size);
    ASSERT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &view, 1, NULL), (size_t) view.size);
    EXPECT_EQ(receive_from_waiting(utest_fixture->receiver, &view, 1, &address, NULL), (size_t) view.size);
}

UTEST_I(vmnl_net_socket_datagram_set_receive_limit, rejects_zero_size, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "a"));
    ASSERT_TRUE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, NULL));
    EXPECT_FALSE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, 0, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive(utest_fixture->receiver, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_set_receive_limit, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, NULL));
}
