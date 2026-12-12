#include "../stream/socket_stream_tests.h"

LISTENER_FIXTURE_I(vmnl_net_socket_listener_wait_for, types)

UTEST_I(vmnl_net_socket_listener_wait_for, returns_readable_with_waiting_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, &error), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_listener_wait_for, times_out_without_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ETIMEDOUT);
}

UTEST_I(vmnl_net_socket_listener_wait_for, rejects_unknown_events, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, 0, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    error = UINT32_MAX;
    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, UINT32_C(4), 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_listener_wait_for, rejects_writable, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE | VMNL_NET_SOCKET_WRITABLE, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_listener_wait_for, returns_readable_with_unlimited_timeout, NTYPES)
{
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, NULL), VMNL_NET_SOCKET_READABLE);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_listener_wait_for, accepts_null_error, NTYPES)
{
    EXPECT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, 0, NULL), (VmnlNetSocketEvents) 0);
}
