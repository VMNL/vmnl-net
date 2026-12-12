#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

CONTEXT_FIXTURE_I(vmnl_net_socket_stream_set_no_delay, types)

UTEST_I(vmnl_net_socket_stream_set_no_delay, fails_when_system_lacks_memory, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *netsock = create_stream(utest_fixture->type);

    ASSERT_NE(netsock, NULL);
    fail_system_call(&setsockopt_fault, 0, -1, ENOMEM);
    EXPECT_FALSE(vmnl_net_socket_stream_set_no_delay(netsock, true, &error));
    EXPECT_EQ(error, VMNL_NET_ENOMEM);
    clear_system_faults();
    vmnl_net_socket_stream_destroy(netsock);
}
