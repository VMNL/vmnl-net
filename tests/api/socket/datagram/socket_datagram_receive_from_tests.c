#include "socket_datagram_tests.h"

DATAGRAM_PAIR_FIXTURE_I(vmnl_net_socket_datagram_receive_from, types)

UTEST_I(vmnl_net_socket_datagram_receive_from, stores_datagram_and_sender, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hello"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, &error), (size_t) 5);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(data_equals(buffer, "hello"));
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &utest_fixture->sender_address));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, stores_datagrams_one_after_another, NTYPES)
{
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "ab"));
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "cde"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, NULL), (size_t) 2);
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, NULL), (size_t) 3);
    EXPECT_TRUE(data_equals(buffer, "abcde"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, stores_empty_datagram, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, ""));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_buffer_is_empty(buffer));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, grows_buffer_for_largest_datagram, NTYPES)
{
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, NULL), (size_t) 2);
    EXPECT_GE(vmnl_net_buffer_capacity(buffer), (size_t) VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, fails_when_flat_buffer_is_smaller_than_max_size, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address = {.port = 1};
    VmnlNetAddress unchanged = address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_FLAT, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &unchanged));
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hi"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, fails_at_receive_limit, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "a"));
    ASSERT_TRUE(vmnl_net_socket_datagram_set_receive_limit(utest_fixture->receiver, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE, NULL));
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hi"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, fails_with_eagain_when_nothing_waits, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    EXPECT_TRUE(vmnl_net_buffer_is_empty(buffer));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_receive_from, accepts_null_error, NTYPES)
{
    VmnlNetAddress address;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_to(utest_fixture->sender, &utest_fixture->receiver_address, "hi"));
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->receiver, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_datagram_receive_from(utest_fixture->receiver, buffer, &address, NULL), (size_t) 2);
    vmnl_net_buffer_destroy(buffer);
}
