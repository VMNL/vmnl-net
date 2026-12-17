#include "socket_stream_tests.h"

LISTENER_FIXTURE_I(vmnl_net_socket_stream_connect, types)

UTEST_I(vmnl_net_socket_stream_connect, starts_connection_to_listener, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    EXPECT_TRUE(vmnl_net_socket_stream_connect(client, &utest_fixture->address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    EXPECT_NE(server, NULL);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_connect, completes_connection_to_listener, NTYPES)
{
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);

    ASSERT_NE(client, NULL);
    EXPECT_TRUE(connect_waiting(client, &utest_fixture->address));
    vmnl_net_socket_stream_destroy(client);
}

UTEST(vmnl_net_socket_stream_connect, fails_with_ipv6_address_on_ipv4_socket)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *client = create_stream(&types[0]);
    VmnlNetAddress address;

    ASSERT_NE(context, NULL);
    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_address_make("::1", 9, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_stream_connect(client, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EAFNOSUPPORT);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_context_destroy(context);
}

UTEST(vmnl_net_socket_stream_connect, fails_with_ipv6_wildcard_on_ipv4_socket)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *client = create_stream(&types[0]);
    VmnlNetAddress address;

    ASSERT_NE(context, NULL);
    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_address_make(types[1].wildcard, 9, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_stream_connect(client, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EAFNOSUPPORT);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_connect, fails_with_port_zero_except_on_linux, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetAddress address;
    bool started;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    started = vmnl_net_socket_stream_connect(client, &address, &error);
    EXPECT_EQ(started, CURRENT_SYSTEM == SYSTEM_LINUX);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_LINUX) ? VMNL_NET_SUCCESS : VMNL_NET_EADDRNOTAVAIL);
    vmnl_net_socket_stream_destroy(client);
}

UTEST(vmnl_net_socket_stream_connect, fails_while_connecting)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();
    VmnlNetAddress address;

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make(types[0].foreign, FOREIGN_PORT, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_stream_connect(netsock, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EALREADY);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_connect, fails_when_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_FALSE(vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &error));
    EXPECT_EQ(error, VMNL_NET_EISCONN);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_connect, fails_when_connected_without_wait, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, NULL));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_FALSE(vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &error));
    EXPECT_EQ(error, VMNL_NET_EISCONN);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_connect, connects_again_on_windows_only_after_refused_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    bool connected;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, NULL), (VmnlNetSocketEvents) 0);
    connected = vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &error);
    EXPECT_EQ(connected, CURRENT_SYSTEM == SYSTEM_WINDOWS);
    EXPECT_EQ(error == VMNL_NET_SUCCESS, connected);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_connect, connects_again_on_windows_only_after_refused_connection_not_read, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    bool connected;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    connected = vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &error);
    EXPECT_EQ(connected, CURRENT_SYSTEM == SYSTEM_WINDOWS);
    EXPECT_EQ(error == VMNL_NET_SUCCESS, connected);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_connect, connects_at_third_call_on_linux_after_refused_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    bool connected;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, 0, NULL), (VmnlNetSocketEvents) 0);
    ASSERT_EQ(vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, NULL), CURRENT_SYSTEM == SYSTEM_WINDOWS);
    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, NULL);
    connected = vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &error);
    EXPECT_EQ(connected, CURRENT_SYSTEM == SYSTEM_LINUX);
    EXPECT_EQ(error == VMNL_NET_SUCCESS, connected);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, NULL), (CURRENT_SYSTEM == SYSTEM_MACOS) ? 0 : VMNL_NET_SOCKET_STREAM_CONNECTED);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_connect, fails_after_peer_reset, NTYPES)
{
    VmnlNetError first = UINT32_MAX;
    VmnlNetError second = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    abort_waiting(server, netsock);
    vmnl_net_socket_listener_destroy(utest_fixture->listener);
    utest_fixture->listener = NULL;
    EXPECT_FALSE(vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &first));
    EXPECT_EQ(first, VMNL_NET_EISCONN);
    EXPECT_FALSE(vmnl_net_socket_stream_connect(netsock, &utest_fixture->address, &second));
    EXPECT_EQ(second, VMNL_NET_EISCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST(vmnl_net_socket_stream_connect, reaches_ipv4_peer_from_ipv6_socket)
{
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketListener *listener = create_listener(&types[0]);
    VmnlNetSocketStream *client = create_stream(&types[1]);
    VmnlNetSocketStream *server;
    VmnlNetAddress address;

    ASSERT_NE(context, NULL);
    ASSERT_NE(listener, NULL);
    ASSERT_NE(client, NULL);
    ASSERT_TRUE(listen_loopback(listener, &types[0], &address));
    EXPECT_TRUE(connect_waiting(client, &address));
    server = accept_waiting(listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    ASSERT_TRUE(send_text(client, "hi"));
    EXPECT_TRUE(receive_equals(server, "hi"));
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_connect, accepts_null_error, NTYPES)
{
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);

    ASSERT_NE(client, NULL);
    EXPECT_TRUE(vmnl_net_socket_stream_connect(client, &utest_fixture->address, NULL));
    vmnl_net_socket_stream_destroy(client);
}
