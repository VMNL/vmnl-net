#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_send, types)

UTEST_I(vmnl_net_socket_stream_send, sends_stored_bytes_to_peer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    EXPECT_EQ(vmnl_net_socket_stream_send(utest_fixture->client, buffer, &error), (size_t) 2);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "hi"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_send, drops_bytes_sent, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_send(utest_fixture->client, buffer, NULL), (size_t) 2);
    EXPECT_TRUE(vmnl_net_buffer_is_empty(buffer));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_send, sends_wrapped_ring_in_order, NTYPES)
{
    VmnlNetBuffer *buffer = create_wrapped_ring();

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "ab"));
    EXPECT_EQ(vmnl_net_socket_stream_send(utest_fixture->client, buffer, NULL), (size_t) 3);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "xab"));
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_send, keeps_bytes_not_sent_when_send_buffer_is_full, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);
    size_t nstored = 0;
    size_t nsent = 0;
    size_t nbytes = 1;

    ASSERT_NE(buffer, NULL);
    for (int it = 0; it < 10000 && nbytes != 0; it++) {
        if (vmnl_net_buffer_size(buffer) == 0) {
            ASSERT_TRUE(store_bytes(buffer, 65536));
            nstored += 65536;
        }
        nbytes = vmnl_net_socket_stream_send(utest_fixture->client, buffer, &error);
        nsent += nbytes;
    }
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    EXPECT_EQ(vmnl_net_buffer_size(buffer), nstored - nsent);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_send, sends_first_chunks_with_more_than_max_views, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_CHUNKED, 0, NULL);
    size_t nbytes;

    ASSERT_NE(buffer, NULL);
    for (int it = 0; it <= VMNL_NET_SOCKET_MAX_VIEWS; it++) {
        ASSERT_TRUE(store_bytes(buffer, VMNL_NET_BUFFER_CHUNK_SIZE));
    }
    nbytes = vmnl_net_socket_stream_send(utest_fixture->client, buffer, &error);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_GT(nbytes, (size_t) 0);
    EXPECT_LE(nbytes, VMNL_NET_SOCKET_MAX_VIEWS * VMNL_NET_BUFFER_CHUNK_SIZE);
    EXPECT_EQ(vmnl_net_buffer_size(buffer), (VMNL_NET_SOCKET_MAX_VIEWS + 1) * VMNL_NET_BUFFER_CHUNK_SIZE - nbytes);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_send, rejects_empty_buffer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_send(utest_fixture->client, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    vmnl_net_buffer_destroy(buffer);
}

UTEST_I(vmnl_net_socket_stream_send, accepts_null_error, NTYPES)
{
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, NULL);

    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    EXPECT_EQ(vmnl_net_socket_stream_send(utest_fixture->client, buffer, NULL), (size_t) 2);
    vmnl_net_buffer_destroy(buffer);
}
