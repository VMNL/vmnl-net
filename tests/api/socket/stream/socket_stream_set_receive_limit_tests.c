#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_set_receive_limit, types)

UTEST_I(vmnl_net_socket_stream_set_receive_limit, sets_receive_limit, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 3, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 3);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_set_receive_limit, keeps_receive_into_views_unlimited, NTYPES)
{
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 3, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    EXPECT_TRUE(receive_equals(utest_fixture->server, "hello"));
}

UTEST_I(vmnl_net_socket_stream_set_receive_limit, rejects_zero_size, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 3, NULL));
    EXPECT_FALSE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 0, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 3);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_set_receive_limit, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 3, NULL));
}
