#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

CONNECTION_FIXTURE_I(vmnl_net_socket_stream_shutdown, types)

UTEST_I(vmnl_net_socket_stream_shutdown, succeeds_when_system_gives_econnreset, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    fail_system_call(&shutdown_fault, 0, -1, ECONNRESET);
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    clear_system_faults();
}

UTEST_I(vmnl_net_socket_stream_shutdown, succeeds_when_system_gives_econnaborted, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    fail_system_call(&shutdown_fault, 0, -1, ECONNABORTED);
    EXPECT_TRUE(vmnl_net_socket_stream_shutdown(utest_fixture->client, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    clear_system_faults();
}

UTEST_I(vmnl_net_socket_stream_shutdown, fails_with_system_error, NTYPES)
{
    VmnlNetError error = UINT32_MAX;

    fail_system_call(&shutdown_fault, 0, -1, EINVAL);
    EXPECT_FALSE(vmnl_net_socket_stream_shutdown(utest_fixture->client, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    clear_system_faults();
}
