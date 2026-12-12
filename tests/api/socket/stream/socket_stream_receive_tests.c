#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_receive, types)

UTEST_I(vmnl_net_socket_stream_receive, stores_bytes_received, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, &error), (size_t) 5);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(data_equals(buffer, "hello"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, stores_bytes_after_stored_bytes, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(send_text(utest_fixture->client, "cd"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    ASSERT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    EXPECT_TRUE(data_equals(buffer, "abcd"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, fills_wrapped_ring_in_order, NTYPES)
{
    VmnlNetBuffer *buffer = create_wrapped_ring();

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_text(utest_fixture->client, "abc"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 3);
    EXPECT_TRUE(data_equals(buffer, "xabc"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, fills_only_free_space, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_FLAT, 3, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 3);
    EXPECT_TRUE(data_equals(buffer, "hel"));
    EXPECT_TRUE(receive_equals(utest_fixture->server, "lo"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, grows_buffer_without_free_space, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    EXPECT_GE(vmnl_net_buffer_capacity(buffer), (size_t) VMNL_NET_SOCKET_RECEIVE_ALLOCATION);
    EXPECT_TRUE(data_equals(buffer, "hi"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, grows_full_buffer_by_receive_allocation, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 2, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(send_text(utest_fixture->client, "cd"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    EXPECT_GE(vmnl_net_buffer_capacity(buffer), (size_t) 2 + VMNL_NET_SOCKET_RECEIVE_ALLOCATION);
    EXPECT_TRUE(data_equals(buffer, "abcd"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, grows_full_buffer_to_receive_limit, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 2, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 1002, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "cd"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    EXPECT_GE(vmnl_net_buffer_capacity(buffer), (size_t) 1002);
    EXPECT_TRUE(data_equals(buffer, "abcd"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, stops_at_receive_limit, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 3, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 3);
    EXPECT_TRUE(data_equals(buffer, "hel"));
    EXPECT_TRUE(receive_equals(utest_fixture->server, "lo"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, stops_at_receive_limit_in_wrapped_ring, NTYPES)
{
    VmnlNetBuffer *buffer = create_wrapped_ring();

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 3, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "abc"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    EXPECT_TRUE(data_equals(buffer, "xab"));
    EXPECT_TRUE(receive_equals(utest_fixture->server, "c"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, grows_buffer_up_to_receive_limit, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 2, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 4, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "cdef"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    EXPECT_TRUE(data_equals(buffer, "abcd"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, fails_at_receive_limit, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 2, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "cd"));
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "cd"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, fails_when_buffer_stores_more_than_receive_limit, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "abcd"));
    ASSERT_TRUE(vmnl_net_socket_stream_set_receive_limit(utest_fixture->server, 2, NULL));
    ASSERT_TRUE(send_text(utest_fixture->client, "ef"));
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "ef"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, stops_at_default_receive_limit_of_accepted_socket, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(store_bytes(buffer, VMNL_NET_SOCKET_RECEIVE_LIMIT - 1));
    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 1);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "i"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, stops_at_default_receive_limit_of_created_socket, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(store_bytes(buffer, VMNL_NET_SOCKET_RECEIVE_LIMIT - 1));
    ASSERT_TRUE(send_text(utest_fixture->server, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->client, buffer, NULL), (size_t) 1);
    EXPECT_TRUE(receive_equals(utest_fixture->client, "i"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, stores_nothing_at_end_of_stream, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_buffer_is_empty(buffer));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, fails_with_eagain_when_nothing_waits, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    EXPECT_TRUE(vmnl_net_buffer_is_empty(buffer));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, fails_when_full, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_FLAT, 2, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    ASSERT_TRUE(send_text(utest_fixture->client, "cd"));
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "cd"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_receive, accepts_null_error, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive(utest_fixture->server, buffer, NULL), (size_t) 2);
    vmnl_net_buffer_destroy(buffer);
}
