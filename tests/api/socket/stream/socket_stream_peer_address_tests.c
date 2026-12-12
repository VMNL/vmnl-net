#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_peer_address, types)

UTEST_I(vmnl_net_socket_stream_peer_address, gives_listener_address_on_client, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;

    EXPECT_TRUE(vmnl_net_socket_stream_peer_address(utest_fixture->client, &address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &utest_fixture->address));
}

UTEST_I(vmnl_net_socket_stream_peer_address, gives_client_address_on_accepted_socket, NTYPES)
{
    VmnlNetAddress address;
    VmnlNetAddress client;

    ASSERT_TRUE(vmnl_net_socket_stream_local_address(utest_fixture->client, &client, NULL));
    EXPECT_TRUE(vmnl_net_socket_stream_peer_address(utest_fixture->server, &address, NULL));
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &client));
}

UTEST_I(vmnl_net_socket_stream_peer_address, fails_before_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetAddress address;
    VmnlNetAddress unchanged;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, 9, &address, NULL));
    unchanged = address;
    EXPECT_FALSE(vmnl_net_socket_stream_peer_address(netsock, &address, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    EXPECT_TRUE(vmnl_net_address_is_equal(&address, &unchanged));
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST(vmnl_net_socket_stream_peer_address, fails_while_connecting_on_posix_only)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();
    VmnlNetAddress address;
    bool read;

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    read = vmnl_net_socket_stream_peer_address(netsock, &address, &error);
    EXPECT_EQ(read, CURRENT_SYSTEM == SYSTEM_WINDOWS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_SUCCESS : VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_peer_address, fails_after_refused_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_to_closed_port(netsock, utest_fixture->type));
    EXPECT_FALSE(vmnl_net_socket_stream_peer_address(netsock, &address, &error));
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_EINVAL : VMNL_NET_ENOTCONN);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_peer_address, accepts_null_error, NTYPES)
{
    VmnlNetAddress address;

    EXPECT_TRUE(vmnl_net_socket_stream_peer_address(utest_fixture->client, &address, NULL));
}
