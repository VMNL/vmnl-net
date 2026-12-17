#include "socket_stream_tests.h"

static size_t deallocations;

static void counting_deallocate(void *pointer)
{
    deallocations++;
    free(pointer);
}

LISTENER_FIXTURE_I(vmnl_net_socket_stream_destroy, types)

UTEST_I(vmnl_net_socket_stream_destroy, frees_socket, NTYPES)
{
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_destroy(netsock);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
}

UTEST_I(vmnl_net_socket_stream_destroy, frees_accepted_socket, NTYPES)
{
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
    vmnl_net_socket_stream_destroy(client);
}

UTEST_I(vmnl_net_socket_stream_destroy, sends_unsent_bytes_before_end_of_stream, NTYPES)
{
    static uint8_t received[65536];
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = create_stream(utest_fixture->type);
    VmnlNetSocketStream *server;
    size_t nsent;
    size_t nreceived = 0;
    size_t nbytes = 1;

    ASSERT_NE(client, NULL);
    ASSERT_TRUE(connect_waiting(client, &utest_fixture->address));
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    nsent = send_until_full(client, &error);
    ASSERT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_destroy(client);
    while (nbytes != 0) {
        (void) vmnl_net_socket_stream_wait_for(server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
        nbytes = vmnl_net_socket_stream_receive_views(server, &(VmnlNetBufferView) {.data = received, .size = sizeof received}, 1, &error);
        nreceived += nbytes;
    }
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_EQ(nreceived, nsent);
    vmnl_net_socket_stream_destroy(server);
}

UTEST(vmnl_net_socket_stream_destroy, ignores_null_socket)
{
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_destroy(NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 0);
}
