#include "socket_stream_tests.h"

#define RESET_TIMEOUT (VMNL_NET_NANOSECONDS_PER_SECOND / 10) /*!< Time a test waits for a reset that Linux and Windows never give. */

static size_t deallocations;

static void counting_deallocate(void *pointer)
{
    deallocations++;
    free(pointer);
}

/**
 * \brief Receives bytes until a receive gives nothing, waiting for #CONNECT_TIMEOUT at most before each receive.
 * \param netsock Socket to receive from.
 * \param error Error code of the last receive.
 * \return Number of bytes received.
 */
static size_t receive_until_empty(VmnlNetSocketStream *netsock, VmnlNetError *error)
{
    static uint8_t received[65536];
    size_t nreceived = 0;
    size_t nbytes = 1;

    while (nbytes != 0) {
        (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
        nbytes = vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = sizeof received}, 1, error);
        nreceived += nbytes;
    }
    return nreceived;
}

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_abort, types)

UTEST_I(vmnl_net_socket_stream_abort, resets_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[8];

    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->server, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
}

UTEST_I(vmnl_net_socket_stream_abort, resets_accepted_connection, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[8];

    vmnl_net_socket_stream_abort(utest_fixture->server);
    utest_fixture->server = NULL;
    ASSERT_EQ(vmnl_net_socket_stream_wait_for(utest_fixture->client, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    EXPECT_EQ(vmnl_net_socket_stream_receive_views(utest_fixture->client, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
}

UTEST_I(vmnl_net_socket_stream_abort, drops_unsent_bytes, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    size_t nsent = send_until_full(utest_fixture->client, &error);

    ASSERT_EQ(error, VMNL_NET_EAGAIN);
    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    EXPECT_LT(receive_until_empty(utest_fixture->server, &error), nsent);
    if (error == VMNL_NET_EAGAIN) {
        EXPECT_EQ(CURRENT_SYSTEM, SYSTEM_MACOS);
        ASSERT_EQ(vmnl_net_socket_stream_send_views(utest_fixture->server, &(VmnlNetBufferView) {.data = (uint8_t *) "h", .size = 1}, 1, NULL), (size_t) 1);
        (void) receive_until_empty(utest_fixture->server, &error);
    }
    EXPECT_EQ(error, VMNL_NET_ECONNRESET);
}

UTEST_I(vmnl_net_socket_stream_abort, frees_socket, NTYPES)
{
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
}

UTEST_I(vmnl_net_socket_stream_abort, frees_socket_before_connection, NTYPES)
{
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_abort(netsock);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
}

UTEST_I(vmnl_net_socket_stream_abort, frees_socket_after_peer_reset, NTYPES)
{
    abort_waiting(utest_fixture->server, utest_fixture->client);
    utest_fixture->server = NULL;
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
}

UTEST_I(vmnl_net_socket_stream_abort, frees_socket_after_shutdown, NTYPES)
{
    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    ASSERT_TRUE(receive_end(utest_fixture->server));
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 1);
}

UTEST(vmnl_net_socket_stream_abort, ignores_null_socket)
{
    vmnl_net_allocator_set(malloc, realloc, counting_deallocate);
    deallocations = 0;
    vmnl_net_socket_stream_abort(NULL);
    vmnl_net_allocator_set(malloc, realloc, free);
    EXPECT_EQ(deallocations, (size_t) 0);
}

UTEST_I(vmnl_net_socket_stream_abort, keeps_end_of_stream_of_peer_after_shutdown_except_on_macos, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t received[8];
    size_t nreceived;
    uint64_t start;

    ASSERT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, NULL));
    ASSERT_TRUE(receive_end(utest_fixture->server));
    vmnl_net_socket_stream_abort(utest_fixture->client);
    utest_fixture->client = NULL;
    start = vmnl_net_clock_now();
    do {
        nreceived = vmnl_net_socket_stream_receive_views(utest_fixture->server, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error);
    } while (nreceived == 0 && error == VMNL_NET_SUCCESS && vmnl_net_clock_elapsed(start) < RESET_TIMEOUT);
    EXPECT_EQ(nreceived, (size_t) 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_ECONNRESET : VMNL_NET_SUCCESS);
}
