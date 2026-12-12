#include "socket_datagram_tests.h"

DATAGRAM_PAIR_FIXTURE_I(vmnl_net_socket_datagram_send, types)

UTEST_I(vmnl_net_socket_datagram_send, sends_stored_bytes_to_peer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hello"));
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send(utest_fixture->sender, buffer, &error), (size_t) 5);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_buffer_is_empty(buffer));
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hello"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_send, sends_wrapped_ring_as_one_datagram, NTYPES)
{
    VmnlNetBuffer *buffer = create_wrapped_ring();

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send(utest_fixture->sender, buffer, NULL), (size_t) 3);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "xab"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_send, keeps_bytes_on_failure, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    EXPECT_EQ(vmnl_net_socket_datagram_send(utest_fixture->sender, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    EXPECT_TRUE(data_equals(buffer, "hi"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_send, rejects_empty_buffer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send(utest_fixture->sender, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_datagram_send, accepts_null_error, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send(utest_fixture->sender, buffer, NULL), (size_t) 2);
    vmnl_net_buffer_destroy(buffer);
}
