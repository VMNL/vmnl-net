#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_set_keep_alive, types)

UTEST_I(vmnl_net_socket_stream_set_keep_alive, sends_probes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, true, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_GT(socket_option(vmnl_net_socket_stream_handle(utest_fixture->client), SOL_SOCKET, SO_KEEPALIVE), 0);
}

UTEST_I(vmnl_net_socket_stream_set_keep_alive, stops_probes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, true, NULL));
    EXPECT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, false, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(socket_option(vmnl_net_socket_stream_handle(utest_fixture->client), SOL_SOCKET, SO_KEEPALIVE), 0);
}

UTEST(vmnl_net_socket_stream_set_keep_alive, fails_as_unsupported)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream netsock = {.ops = &unsupported_ops};

    EXPECT_FALSE(vmnl_net_socket_stream_set_keep_alive(&netsock, true, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTSUP);
}

UTEST_I(vmnl_net_socket_stream_set_keep_alive, succeeds_after_peer_reset, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    abort_waiting(utest_fixture->server, utest_fixture->client);
    utest_fixture->server = NULL;
    EXPECT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, true, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_set_keep_alive, succeeds_after_peer_reset_with_keep_alive, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, true, NULL));
    abort_waiting(utest_fixture->server, utest_fixture->client);
    utest_fixture->server = NULL;
    EXPECT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, false, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_set_keep_alive, succeeds_after_both_shutdowns, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(shutdown_both(utest_fixture->server, utest_fixture->client));
    EXPECT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->server, true, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_set_keep_alive, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, true, NULL));
}
