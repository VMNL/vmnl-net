#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_send_views, types)

UTEST_I(vmnl_net_socket_stream_send_views, sends_bytes_to_peer, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    EXPECT_EQ(vmnl_net_socket_stream_send_views(utest_fixture->client, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 2);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "hi"));
}

UTEST_I(vmnl_net_socket_stream_send_views, sends_views_in_order, NTYPES)
{
    uint8_t first[2] = {'h', 'e'};
    uint8_t second[3] = {'l', 'l', 'o'};
    VmnlNetBufferView views[2] = {{.data = first, .size = 2}, {.data = second, .size = 3}};

    EXPECT_EQ(vmnl_net_socket_stream_send_views(utest_fixture->client, views, 2, NULL), (size_t) 5);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "hello"));
}

UTEST_I(vmnl_net_socket_stream_send_views, sends_once_connection_completes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;
    uint8_t bytes[2] = {'h', 'i'};
    VmnlNetBufferView view = {.data = bytes, .size = 2};
    size_t nbytes;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_connect(client, &utest_fixture->address, NULL));
    nbytes = vmnl_net_socket_stream_send_views(client, &view, 1, &error);
    if (nbytes == 0) {
        EXPECT_EQ(error, VMNL_NET_EAGAIN);
        ASSERT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_STREAM_CONNECTED);
        nbytes = vmnl_net_socket_stream_send_views(client, &view, 1, &error);
    }
    EXPECT_EQ(nbytes, (size_t) 2);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_TRUE(receive_equals(server, "hi"));
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_when_send_buffer_is_full, NTYPES)
{
    static uint8_t bytes[65536];
    VmnlNetError error = VMNL_NET_SUCCESS;
    size_t it = 0;

    while (error == VMNL_NET_SUCCESS && it < 10000) {
        (void) vmnl_net_socket_stream_send_views(utest_fixture->client, &(VmnlNetBufferView) {.data = bytes, .size = sizeof bytes}, 1, &error);
        it++;
    }
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_after_shutdown, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    EXPECT_EQ(vmnl_net_socket_stream_send_views(utest_fixture->client, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EPIPE);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_before_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_LINUX) ? VMNL_NET_EPIPE : VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST(vmnl_net_socket_stream_send_views, fails_while_connecting)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_send_views, gives_refused_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    uint8_t bytes[2] = {'h', 'i'};
    VmnlNetBufferView view = {.data = bytes, .size = 2};

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_EPIPE : VMNL_NET_ECONNREFUSED);
    error = UINT32_MAX;
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNREFUSED : VMNL_NET_EPIPE);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_after_refused_connection_was_given, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, NULL), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNREFUSED : VMNL_NET_EPIPE);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_after_failed_connection_to_wildcard, NTYPES)
{
    VmnlNetError failure = UINT32_MAX;
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *closed = create_listener(utest_fixture->type);
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(closed, NULL);
    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(listen_loopback(closed, utest_fixture->type, &address));
    vmnl_net_socket_listener_destroy(closed);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, address.port, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_stream_connect(netsock, &address, NULL));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, REFUSAL_TIMEOUT, &failure), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &(VmnlNetBufferView) {.data = (uint8_t *) "hi", .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? failure : VMNL_NET_EPIPE);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_without_view, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    EXPECT_EQ(vmnl_net_socket_stream_send_views(utest_fixture->client, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 0, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_send_views, fails_with_too_many_views, NTYPES)
{
    static VmnlNetBufferView views[VMNL_NET_SOCKET_MAX_VIEWS + 1];
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_send_views(utest_fixture->client, views, VMNL_NET_SOCKET_MAX_VIEWS + 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_send_views, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(send_text(utest_fixture->client, "hi"));
}

UTEST_I(vmnl_net_socket_stream_send_views, gives_peer_reset_except_on_macos, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    vmnl_net_socket_stream_abort(server);
    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &(VmnlNetBufferView) {.data = (uint8_t *) "hi", .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_EPIPE : VMNL_NET_ECONNRESET);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_send_views, gives_peer_reset_again_on_windows_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;
    VmnlNetBufferView view = {.data = (uint8_t *) "hi", .size = 2};

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    vmnl_net_socket_stream_abort(server);
    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_EPIPE : VMNL_NET_ECONNRESET);
    error = UINT32_MAX;
    EXPECT_EQ(vmnl_net_socket_stream_send_views(netsock, &view, 1, &error), (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_ECONNRESET : VMNL_NET_EPIPE);
    vmnl_net_socket_stream_destroy(netsock);
}
