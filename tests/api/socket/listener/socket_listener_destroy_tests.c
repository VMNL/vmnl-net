#include "../stream/socket_stream_tests.h"

static size_t deallocations;

static void counting_deallocate(void *pointer)
{
    deallocations++;
    free(pointer);
}

LISTENER_FIXTURE_I(vmnl_net_socket_listener_destroy, types)

UTEST_I(vmnl_net_socket_listener_destroy, frees_listener, NTYPES)
{
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_listener_destroy(utest_fixture->listener);
    utest_fixture->listener = NULL;
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
}

UTEST_I(vmnl_net_socket_listener_destroy, closes_system_socket, NTYPES)
{
    VmnlNetSocketListener *other = create_listener(utest_fixture->type);

    ASSERT_NE(other, NULL);
    vmnl_net_socket_listener_destroy(utest_fixture->listener);
    utest_fixture->listener = NULL;
    EXPECT_TRUE(vmnl_net_socket_listener_listen(other, &utest_fixture->address, NULL));
    vmnl_net_socket_listener_destroy(other);
}

UTEST_I(vmnl_net_socket_listener_destroy, closes_waiting_connections, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    uint8_t received[8];

    ASSERT_NE(client, NULL);
    ASSERT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    vmnl_net_socket_listener_destroy(utest_fixture->listener);
    utest_fixture->listener = NULL;
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(client, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
    vmnl_net_socket_stream_destroy(client);
}

UTEST(vmnl_net_socket_listener_destroy, ignores_null_socket)
{
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_listener_destroy(NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 0);
}
