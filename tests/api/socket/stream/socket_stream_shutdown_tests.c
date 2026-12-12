#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_shutdown, types)

UTEST_I(vmnl_net_socket_stream_shutdown, ends_stream_after_bytes_sent, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(send_text(utest_fixture->client, "hi"));
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(receive_equals(utest_fixture->server, "hi"));
    EXPECT_TRUE(receive_end(utest_fixture->server));
}

UTEST_I(vmnl_net_socket_stream_shutdown, ends_stream_once_connection_completes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(connect_waiting(client, &utest_fixture->address));
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(client, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_TRUE(receive_end(server));
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_shutdown, keeps_receiving, NTYPES)
{
    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    ASSERT_TRUE(send_text(utest_fixture->server, "ok"));
    EXPECT_TRUE(receive_equals(utest_fixture->client, "ok"));
}

UTEST_I(vmnl_net_socket_stream_shutdown, succeeds_twice, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_shutdown, succeeds_after_peer_reset, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->server, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_shutdown, succeeds_twice_when_accepted, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->server, NULL));
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->server, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_shutdown, succeeds_after_peer_reset_when_seen_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    abort_waiting(utest_fixture->server, utest_fixture->client);
    utest_fixture->server = NULL;
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_shutdown, fails_before_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    EXPECT_FALSE(vmnl_net_socket_stream_shutdown(netsock, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_shutdown, fails_after_refused_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    EXPECT_FALSE(vmnl_net_socket_stream_shutdown(netsock, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_shutdown, fails_when_connection_never_waited, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_connect(client, &utest_fixture->address, NULL));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_FALSE(vmnl_net_socket_stream_shutdown(client, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST(vmnl_net_socket_stream_shutdown, fails_while_connecting)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    EXPECT_FALSE(vmnl_net_socket_stream_shutdown(netsock, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST(vmnl_net_socket_stream_shutdown, keeps_connection_in_progress)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    (void) vmnl_net_socket_stream_shutdown(netsock, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_shutdown, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
}
