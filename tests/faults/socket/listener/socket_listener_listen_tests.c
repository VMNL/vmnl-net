#include "api/socket/stream/socket_stream_tests.h"
#include "faults/socket_system_faults.h"

CONTEXT_FIXTURE_I(vmnl_net_socket_listener_listen, types)

UTEST_I(vmnl_net_socket_listener_listen, fails_when_port_taken_after_bind, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *netsock = create_listener(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    fail_system_call(&listen_fault, 0, -1, EADDRINUSE);
    EXPECT_FALSE(vmnl_net_socket_listener_listen(netsock, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EADDRINUSE);
    clear_system_faults();
    vmnl_net_socket_listener_destroy(netsock);
}

UTEST_I(vmnl_net_socket_listener_listen, fails_when_bound_by_failed_attempt, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *netsock = create_listener(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    fail_system_call(&listen_fault, 0, -1, EADDRINUSE);
    EXPECT_FALSE(vmnl_net_socket_listener_listen(netsock, &address, NULL));
    clear_system_faults();
    EXPECT_FALSE(vmnl_net_socket_listener_listen(netsock, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
    vmnl_net_socket_listener_destroy(netsock);
}
