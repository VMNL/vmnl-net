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

UTEST(vmnl_net_socket_stream_destroy, ignores_null_socket)
{
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_destroy(NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 0);
}
