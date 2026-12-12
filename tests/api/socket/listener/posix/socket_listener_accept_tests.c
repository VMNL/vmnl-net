#include "../../stream/socket_stream_tests.h"

#include <sys/resource.h>
#include <unistd.h>

static int lowest_free_descriptor(void)
{
    int descriptor = dup(STDIN_FILENO);

    close(descriptor);
    return descriptor;
}

LISTENER_FIXTURE_I(vmnl_net_socket_listener_accept, types)

UTEST_I(vmnl_net_socket_listener_accept, keeps_connection_without_descriptor_on_linux_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;
    int descriptor = lowest_free_descriptor();
    struct rlimit limit;

    ASSERT_NE(client, NULL);
    ASSERT_GE(descriptor, 0);
    ASSERT_EQ(vmnl_net_socket_listener_wait_for(utest_fixture->listener, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    ASSERT_EQ(getrlimit(RLIMIT_NOFILE, &limit), 0);
    ASSERT_EQ(setrlimit(RLIMIT_NOFILE, &(struct rlimit) {.rlim_cur = (rlim_t) descriptor, .rlim_max = limit.rlim_max}), 0);
    server = vmnl_net_socket_listener_accept(utest_fixture->listener, NULL, &error);
    setrlimit(RLIMIT_NOFILE, &limit);
    EXPECT_EQ(server, NULL);
    EXPECT_EQ(error, VMNL_NET_EMFILE);
    vmnl_net_socket_stream_destroy(server);
    error = UINT32_MAX;
    server = vmnl_net_socket_listener_accept(utest_fixture->listener, NULL, &error);
    EXPECT_EQ(server == NULL, CURRENT_SYSTEM == SYSTEM_MACOS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_EAGAIN : VMNL_NET_SUCCESS);
    vmnl_net_socket_stream_destroy(server);
    EXPECT_TRUE(receive_end(client));
    vmnl_net_socket_stream_destroy(client);
}
