#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

LISTENER_FIXTURE_I(vmnl_net_socket_stream_send, types)

UTEST_I(vmnl_net_socket_stream_send, fails_with_enotconn_when_never_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    fail_system_call(&sendmsg_fault, 0, -1, ENOTCONN);
    EXPECT_EQ(vmnl_net_socket_stream_send(netsock, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_buffer_destroy(buffer);
}

UTEST(vmnl_net_socket_stream_send, fails_with_eagain_when_connecting)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock = connect_foreign();

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    fail_system_call(&sendmsg_fault, 0, -1, ENOTCONN);
    EXPECT_EQ(vmnl_net_socket_stream_send(netsock, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAGAIN);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_buffer_destroy(buffer);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_stream_send, fails_with_enotconn_when_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 64, NULL);
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(connect_waiting(netsock, &utest_fixture->address));
    ASSERT_NE(buffer, NULL);
    ASSERT_TRUE(append(buffer, "hi"));
    fail_system_call(&sendmsg_fault, 0, -1, ENOTCONN);
    EXPECT_EQ(vmnl_net_socket_stream_send(netsock, buffer, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ENOTCONN);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_buffer_destroy(buffer);
}
