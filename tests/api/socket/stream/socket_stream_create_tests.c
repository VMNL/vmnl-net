#include "socket_stream_tests.h"

static void *failing_allocate(size_t size)
{
    (void) size;
    return NULL;
}

CONTEXT_FIXTURE_I(vmnl_net_socket_stream_create, types)

UTEST_I(vmnl_net_socket_stream_create, creates_stream, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock;

    netsock = vmnl_net_socket_stream_create(utest_fixture->type->stream, utest_fixture->type->version, &error);
    EXPECT_NE(netsock, NULL);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST_I(vmnl_net_socket_stream_create, sends_writes_at_once, NTYPES)
{
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    EXPECT_GT(socket_option(vmnl_net_socket_stream_handle(netsock), IPPROTO_TCP, TCP_NODELAY), 0);
    vmnl_net_socket_stream_destroy(netsock);
}

UTEST(vmnl_net_socket_stream_create, rejects_unknown_type)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_create(0, VMNL_NET_ADDRESS_IPV4, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    EXPECT_EQ(vmnl_net_socket_stream_create(UINT32_MAX, VMNL_NET_ADDRESS_IPV4, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST(vmnl_net_socket_stream_create, rejects_unknown_version)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_stream_create(types[0].stream, 5, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST(vmnl_net_socket_stream_create, fails_without_memory)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);

    ASSERT_NE(context, NULL);
    vmnl_net_allocator_set(failing_allocate, realloc, free);
    EXPECT_EQ(vmnl_net_socket_stream_create(types[0].stream, types[0].version, &error), NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(error, VMNL_NET_ENOMEM);
    vmnl_net_context_destroy(context);
}

UTEST(vmnl_net_socket_stream_create, accepts_null_error)
{
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketStream *netsock;

    ASSERT_NE(context, NULL);
    netsock = vmnl_net_socket_stream_create(types[0].stream, types[0].version, NULL);
    EXPECT_NE(netsock, NULL);
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_context_destroy(context);
}
