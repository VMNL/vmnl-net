#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_receive_views, types)

UTEST_I(vmnl_net_socket_stream_receive_views, receives_bytes_from_peer, NTYPES)
{
    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    EXPECT_TRUE(receive_equals(utest_fixture->server, "hi"));
}

UTEST_I(vmnl_net_socket_stream_receive_views, fills_views_in_order, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t first[2] = {0};
    uint8_t second[8] = {0};
    VmnlNetBufferView views[2] = {{.data = first, .size = 2}, {.data = second, .size = 8}};

    ASSERT_TRUE(send_text(utest_fixture->client, "hello"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, views, 2, &error), (size_t) 5);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(memcmp(first, "he", 2), 0);
    EXPECT_EQ(memcmp(second, "llo", 3), 0);
}

UTEST_I(vmnl_net_socket_stream_receive_views, receives_once_connection_completes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_connect(client, &utest_fixture->address, &error));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    ASSERT_TRUE(send_text(server, "hi"));
    EXPECT_TRUE(receive_equals(client, "hi"));
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_receive_views, fails_when_no_byte_waits, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[8];

    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
}

UTEST_I(vmnl_net_socket_stream_receive_views, gives_end_of_stream_after_shutdown, NTYPES)
{
    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    EXPECT_TRUE(receive_end(utest_fixture->server));
}

UTEST_I(vmnl_net_socket_stream_receive_views, gives_end_of_stream_after_destruction, NTYPES)
{
    vmnl_net_socket_stream_destroy(utest_fixture->client);
    utest_fixture->client = NULL;
    EXPECT_TRUE(receive_end(utest_fixture->server));
}

UTEST_I(vmnl_net_socket_stream_receive_views, fails_before_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    uint8_t received[8];

    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_EINVAL : VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST(vmnl_net_socket_stream_receive_views, fails_while_connecting)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();
    uint8_t received[8];

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_receive_views, gives_refused_connection_once_on_posix, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    uint8_t received[8];
    VmnlNetBufferView view = {.data = received, .size = 8};

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNREFUSED);
    error = UINT32_MAX;
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNREFUSED : VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_receive_views, fails_after_failed_connection_to_wildcard, NTYPES)
{
    VmnlNetError failure = UINT32_MAX;
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *closed = create_listener(utest_fixture->type);
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetAddress address;
    uint8_t received[8];

    ASSERT_NE(closed, NULL);
    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(listen_loopback(closed, utest_fixture->type, &address));
    vmnl_net_socket_listener_destroy(closed);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, address.port, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_stream_connect(netsock, &address, NULL));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, REFUSAL_TIMEOUT, &failure), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? failure : VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_receive_views, fails_without_view, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[8];

    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 8}, 0, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_receive_views, fails_with_empty_views_when_nothing_waits_except_on_macos, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[1];

    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 0}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_SUCCESS : VMNL_NET_EAGAIN);
}

UTEST_I(vmnl_net_socket_stream_receive_views, returns_zero_with_empty_views_when_bytes_wait, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[1];

    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 0}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_receive_views, returns_zero_with_empty_views_at_end_of_stream, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[1];

    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 0}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_receive_views, accepts_null_error, NTYPES)
{
    uint8_t received[8];

    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, NULL), (size_t) 2);
}

UTEST_I(vmnl_net_socket_stream_receive_views, fails_with_too_many_views, NTYPES)
{
    static VmnlNetBufferView views[VMNL_NET_SOCKET_MAX_VIEWS + 1];
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, views, VMNL_NET_SOCKET_MAX_VIEWS + 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_receive_views, gives_peer_reset, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;
    uint8_t received[8];

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    vmnl_net_socket_stream_abort(server);
    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_receive_views, gives_peer_reset_again_on_windows_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;
    uint8_t received[8];
    VmnlNetBufferView view = {.data = received, .size = 8};

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    vmnl_net_socket_stream_abort(server);
    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
    error = UINT32_MAX;
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNRESET : VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(netsock);
}
