#include "../stream/socket_stream_tests.h"

static void *failing_allocate(size_t size)
{
    (void) size;
    return NULL;
}

CONTEXT_FIXTURE_I(vmnl_net_socket_listener_create, types)

UTEST_I(vmnl_net_socket_listener_create, creates_listener, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *netsock;

    netsock = vmnl_net_socket_listener_create(utest_fixture->type->listener, utest_fixture->type->version, &error);
    EXPECT_NE(netsock, NULL);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    vmnl_net_socket_listener_destroy(netsock);
}

UTEST(vmnl_net_socket_listener_create, rejects_unknown_type)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_listener_create(0, VMNL_NET_ADDRESS_IPV4, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    EXPECT_EQ(vmnl_net_socket_listener_create(UINT32_MAX, VMNL_NET_ADDRESS_IPV4, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST(vmnl_net_socket_listener_create, rejects_unknown_version)
{
    VmnlNetError error = UINT32_MAX;

    EXPECT_EQ(vmnl_net_socket_listener_create(types[0].listener, 5, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST(vmnl_net_socket_listener_create, fails_without_memory)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);

    ASSERT_NE(context, NULL);
    vmnl_net_allocator_set(failing_allocate, realloc, free);
    EXPECT_EQ(vmnl_net_socket_listener_create(types[0].listener, types[0].version, &error), NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(error, VMNL_NET_ENOMEM);
    vmnl_net_context_destroy(context);
}

UTEST(vmnl_net_socket_listener_create, accepts_null_error)
{
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketListener *netsock;

    ASSERT_NE(context, NULL);
    netsock = vmnl_net_socket_listener_create(types[0].listener, types[0].version, NULL);
    EXPECT_NE(netsock, NULL);
    vmnl_net_socket_listener_destroy(netsock);
    vmnl_net_context_destroy(context);
}
