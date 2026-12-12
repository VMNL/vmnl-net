#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

CONTEXT_FIXTURE_I(vmnl_net_socket_stream_local_address, types)

UTEST_I(vmnl_net_socket_stream_local_address, fails_when_system_lacks_resources, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(netsock, NULL);
    fail_system_call(&getsockname_fault, 0, -1, ENOBUFS);
    EXPECT_FALSE(vmnl_net_socket_stream_local_address(netsock, &address, &error));
    EXPECT_EQ(error, VMNL_NET_ENOBUFS);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(netsock);
}
