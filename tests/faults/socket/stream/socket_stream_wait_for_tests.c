#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

LISTENER_FIXTURE_I(vmnl_net_socket_stream_wait_for, types)

UTEST_I(vmnl_net_socket_stream_wait_for, returns_readable_when_poll_ends_early, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    ASSERT_TRUE(send_text(server, "hi"));
    fail_system_call(&poll_fault, 0, 0, 0);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, &error), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, returns_readable_after_interrupted_poll, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    ASSERT_TRUE(send_text(server, "hi"));
    fail_system_call(&poll_fault, 0, -1, EINTR);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, &error), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_when_system_lacks_memory, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    fail_system_call(&poll_fault, 0, -1, ENOMEM);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_WRITABLE, 0, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ENOMEM);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_connected_when_system_lacks_memory, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    fail_system_call(&getsockopt_fault, 0, -1, ENOBUFS);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_enotconn_when_system_gives_einval, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    fail_system_call(&getpeername_fault, 0, -1, EINVAL);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, fails_with_connected_when_poll_lacks_memory, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    fail_system_call(&poll_fault, 0, -1, ENOMEM);
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ENOMEM);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_wait_for, polls_once_with_timeout_under_one_millisecond, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);

    ASSERT_NE(client, NULL);
    poll_fault.ncalls = 0;
    EXPECT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_READABLE, MILLISECOND / 2, &error), (VmnlNetSocketEvents) 0);
    EXPECT_EQ(error, VMNL_NET_ETIMEDOUT);
    EXPECT_EQ(poll_fault.ncalls, 1);
    vmnl_net_socket_stream_destroy(client);
}
