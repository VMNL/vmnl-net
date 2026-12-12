#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

#include <unistd.h>

UTEST(vmnl_net_socket_stream_create, closes_socket_when_system_lacks_memory)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    int descriptor = dup(STDIN_FILENO);
    int lowest;

    ASSERT_NE(context, NULL);
    ASSERT_GE(descriptor, 0);
    close(descriptor);
    fail_system_call(&setsockopt_fault, 0, -1, ENOBUFS);
    EXPECT_EQ(vmnl_net_socket_stream_create(types[1].stream, types[1].version, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    clear_system_faults();
    lowest = dup(STDIN_FILENO);
    close(lowest);
    EXPECT_EQ(lowest, descriptor);
    vmnl_net_context_destroy(context);
}
