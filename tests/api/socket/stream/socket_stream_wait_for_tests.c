#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_wait_for, types)

UTEST_I(vmnl_net_socket_stream_wait_for, returns_writable_after_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_WRITABLE, 0, &error), VMNL_NET_SOCKET_WRITABLE);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_readable_when_bytes_wait, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, &error), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_readable_at_end_of_stream, NTYPES)
{
    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_only_events_that_came, NTYPES)
{
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE, 0, NULL), VMNL_NET_SOCKET_WRITABLE);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_readable_alone_when_send_buffer_is_full, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    ASSERT_NE(send_until_full(utest_fixture->server, &error), (size_t) 0);
    ASSERT_EQ(error, VMNL_NET_EAGAIN);
    EXPECT_EQ(wait_for_full_buffer(utest_fixture->server, VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE, NULL), VMNL_NET_SOCKET_READABLE);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_every_event_asked_when_connection_resets, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    abort_waiting(utest_fixture->client, utest_fixture->server);
    utest_fixture->client = NULL;
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE, 0, &error), VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_when_peer_reset_before_wait_except_on_windows, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_connect(client, &utest_fixture->address, NULL));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    abort_waiting(server, client);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, &error), (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_SOCKET_STREAM_CONNECTED : 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_SUCCESS : VMNL_NET_ECONNRESET);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_readable_with_unlimited_timeout, NTYPES)
{
    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, NULL), VMNL_NET_SOCKET_READABLE);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_timeout_when_no_byte_waits, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ETIMEDOUT);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_without_event, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, 0, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_unknown_event, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_WRITABLE | 8, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_connected_and_other_event, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_STREAM_CONNECTED | VMNL_NET_SOCKET_WRITABLE, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_connected_once_connection_completes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, &error), VMNL_NET_SOCKET_STREAM_CONNECTED);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_connected_at_once_when_seen_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), VMNL_NET_SOCKET_STREAM_CONNECTED);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_connected_at_once_when_accepted, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), VMNL_NET_SOCKET_STREAM_CONNECTED);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_wait_for, gives_refused_connection_once_on_posix, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNREFUSED);
    error = UINT32_MAX;
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNREFUSED : VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_connected_when_never_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST(vmnl_net_socket_stream_wait_for, fails_with_eagain_while_connecting)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_eagain_with_connected_after_filling_send_buffer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    ASSERT_NE(send_until_full(client, &error), (size_t) 0);
    ASSERT_EQ(error, VMNL_NET_EAGAIN);
    EXPECT_EQ(wait_for_full_buffer(client, VMNL_NET_SOCKET_STREAM_CONNECTED, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_at_once_when_never_connected_on_linux_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    uint64_t start = vmnl_net_clock_now();

    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE, 20 * MILLISECOND, &error), (CURRENT_SYSTEM == SYSTEM_LINUX) ? (VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE) : 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_LINUX) ? VMNL_NET_SUCCESS : VMNL_NET_ETIMEDOUT);
    EXPECT_EQ(vmnl_net_clock_elapsed(start) >= 20 * MILLISECOND, CURRENT_SYSTEM != SYSTEM_LINUX);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_wait_for, accepts_null_error, NTYPES)
{
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_WRITABLE, 0, NULL), VMNL_NET_SOCKET_WRITABLE);
}
