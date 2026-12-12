#include "../stream/socket_stream_tests.h"

LISTENER_FIXTURE_I(vmnl_net_socket_listener_accept, types)

static void *failing_allocate(size_t size)
{
    (void) size;
    return NULL;
}

UTEST_I(vmnl_net_socket_listener_accept, accepts_waiting_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;
    VmnlNetAddress address;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, &address, &error);
    EXPECT_NE(server, NULL);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(vmnl_net_address_version(&address), utest_fixture->type->version);
    EXPECT_NE(address.port, VMNL_NET_ADDRESS_ANY_PORT);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_listener_accept, accepts_null_address, NTYPES)
{
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    EXPECT_NE(server, NULL);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_listener_accept, accepts_socket_sending_writes_at_once, NTYPES)
{
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_GT(socket_option(vmnl_net_socket_stream_handle(server), IPPROTO_TCP, TCP_NODELAY), 0);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_listener_accept, accepts_socket_out_of_child_processes, NTYPES)
{
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_FALSE(is_inherited(vmnl_net_socket_stream_handle(server)));
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_listener_accept, accepts_reset_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;
    uint8_t received[8];

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(connect_waiting(client, &utest_fixture->address));
    vmnl_net_socket_stream_abort(client);
    server = accept_waiting(utest_fixture->listener, NULL, &error);
    ASSERT_NE(server, NULL);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    (void) vmnl_net_socket_stream_wait_for(server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(server, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
    vmnl_net_socket_stream_destroy(server);
}

UTEST_I(vmnl_net_socket_listener_accept, fails_without_waiting_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    VmnlNetAddress kept;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, 9, &address, NULL));
    kept = address;
    EXPECT_EQ(vmnl_net_socket_listener_accept(utest_fixture->listener, &address, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &kept));
}

UTEST_I(vmnl_net_socket_listener_accept, fails_when_not_listening, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *listener = create_listener(utest_fixture->type);

    ASSERT_NE(listener, NULL);
    EXPECT_EQ(vmnl_net_socket_listener_accept(listener, NULL, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    vmnl_net_socket_listener_destroy(listener);
}

UTEST_I(vmnl_net_socket_listener_accept, keeps_connection_without_memory, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    ASSERT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    vmnl_net_allocator_set(failing_allocate, realloc, free);
    EXPECT_EQ(vmnl_net_socket_listener_accept(utest_fixture->listener, NULL, &error), NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(error, VMNL_NET_ENOMEM);
    server = vmnl_net_socket_listener_accept(utest_fixture->listener, NULL, NULL);
    EXPECT_NE(server, NULL);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST(vmnl_net_socket_listener_accept, accepts_ipv4_peer_on_ipv6_listener)
{
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketListener *listener = create_listener(&types[1]);
    VmnlNetSocketStream *client;
    VmnlNetSocketStream *server;
    VmnlNetAddress address;
    VmnlNetAddress peer;
    struct sockaddr_storage storage;
    socklen_t length = sizeof storage;

    ASSERT_NE(context, NULL);
    ASSERT_NE(listener, NULL);
    ASSERT_TRUE(vmnl_net_address_make(types[1].wildcard, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_listen(listener, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_local_address(listener, &address, NULL));
    ASSERT_TRUE(vmnl_net_address_make(types[0].loopback, address.port, &address, NULL));
    client = connect_client(&types[0], &address);
    ASSERT_NE(client, NULL);
    server = accept_waiting(listener, &peer, NULL);
    ASSERT_NE(server, NULL);
    EXPECT_EQ(vmnl_net_address_version(&peer), VMNL_NET_ADDRESS_IPV4);
    EXPECT_EQ(getsockname(vmnl_net_socket_stream_handle(server), (struct sockaddr *) &storage, &length), 0);
    EXPECT_EQ((int) storage.ss_family, AF_INET6);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_listener_accept, accepts_null_error, NTYPES)
{
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;
    VmnlNetAddress address;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, &address, NULL);
    EXPECT_NE(server, NULL);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}
