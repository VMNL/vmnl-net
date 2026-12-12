#include "socket_stream_tests.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_set_receive_buffer_size, types)

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, sets_size_of_64_kib, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->client, 65536, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(socket_option(vmnl_net_socket_stream_handle(utest_fixture->client), SOL_SOCKET, SO_RCVBUF), (CURRENT_SYSTEM == SYSTEM_LINUX) ? 131072 : 65536);
}

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, rejects_zero_size, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_FALSE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->client, 0, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, rejects_size_above_int_max, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_FALSE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->client, (size_t) INT_MAX + 1, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST(vmnl_net_socket_stream_set_receive_buffer_size, fails_as_unsupported)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream netsock = {.ops = &unsupported_ops};

    EXPECT_FALSE(vmnl_net_socket_stream_set_receive_buffer_size(&netsock, 65536, &error));
    EXPECT_EQ(error, VMNL_NET_ENOTSUP);
}

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, succeeds_after_peer_reset, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    abort_waiting(utest_fixture->server, utest_fixture->client);
    utest_fixture->server = NULL;
    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->client, 65536, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, succeeds_after_peer_reset_with_keep_alive, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(vmnl_net_socket_stream_set_keep_alive(utest_fixture->client, true, NULL));
    abort_waiting(utest_fixture->server, utest_fixture->client);
    utest_fixture->server = NULL;
    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->client, 65536, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, succeeds_after_both_shutdowns, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    ASSERT_TRUE(shutdown_both(utest_fixture->server, utest_fixture->client));
    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->server, 65536, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_stream_set_receive_buffer_size, accepts_null_error, NTYPES)
{
    EXPECT_TRUE(vmnl_net_socket_stream_set_receive_buffer_size(utest_fixture->client, 65536, NULL));
}
