#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

#include <unistd.h>

CONTEXT_FIXTURE_I(vmnl_net_socket_listener_create, types)

UTEST_I(vmnl_net_socket_listener_create, closes_socket_when_system_lacks_memory, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    int descriptor = dup(STDIN_FILENO);
    int lowest;

    ASSERT_GE(descriptor, 0);
    close(descriptor);
    fail_system_call(&setsockopt_fault, (utest_fixture->type->version == VMNL_NET_ADDRESS_IPV6) ? 1 : 0, -1, ENOBUFS);
    EXPECT_EQ(vmnl_net_socket_listener_create(utest_fixture->type->listener, utest_fixture->type->version, &error), NULL);
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    clear_system_faults();
    lowest = dup(STDIN_FILENO);
    close(lowest);
    EXPECT_EQ(lowest, descriptor);
}
