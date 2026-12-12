#include "../stream/socket_stream_tests.h"

LISTENER_FIXTURE_I(vmnl_net_socket_listener_listen, types)

UTEST_I(vmnl_net_socket_listener_listen, fails_when_port_listened, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *other = create_listener(utest_fixture->type);

    ASSERT_NE(other, NULL);
    EXPECT_FALSE(vmnl_net_socket_listener_listen(other, &utest_fixture->address, &error));
    EXPECT_EQ(error, VMNL_NET_EADDRINUSE);
    vmnl_net_socket_listener_destroy(other);
}

UTEST_I(vmnl_net_socket_listener_listen, fails_with_wildcard_when_port_listened_except_on_macos, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *other = create_listener(utest_fixture->type);
    VmnlNetAddress address;
    bool listening;

    ASSERT_NE(other, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, utest_fixture->address.port, &address, NULL));
    listening = vmnl_net_socket_listener_listen(other, &address, &error);
    EXPECT_EQ(listening, CURRENT_SYSTEM == SYSTEM_MACOS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_SUCCESS : VMNL_NET_EADDRINUSE);
    vmnl_net_socket_listener_destroy(other);
}

UTEST_I(vmnl_net_socket_listener_listen, fails_when_port_listened_on_wildcard_except_on_macos, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *wildcard = create_listener(utest_fixture->type);
    VmnlNetSocketListener *other = create_listener(utest_fixture->type);
    VmnlNetAddress address;
    VmnlNetError refusal = (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_EACCES : VMNL_NET_EADDRINUSE;
    bool listening;

    ASSERT_NE(wildcard, NULL);
    ASSERT_NE(other, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_listen(wildcard, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_local_address(wildcard, &address, NULL));
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, address.port, &address, NULL));
    listening = vmnl_net_socket_listener_listen(other, &address, &error);
    EXPECT_EQ(listening, CURRENT_SYSTEM == SYSTEM_MACOS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_SUCCESS : refusal);
    vmnl_net_socket_listener_destroy(other);
    vmnl_net_socket_listener_destroy(wildcard);
}

UTEST(vmnl_net_socket_listener_listen, fails_when_port_listened_by_ipv4_listener_except_on_macos)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketListener *ipv4 = create_listener(&types[0]);
    VmnlNetSocketListener *ipv6 = create_listener(&types[1]);
    VmnlNetAddress address;
    bool listening;

    ASSERT_NE(context, NULL);
    ASSERT_NE(ipv4, NULL);
    ASSERT_NE(ipv6, NULL);
    ASSERT_TRUE(vmnl_net_address_make(types[0].wildcard, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_listen(ipv4, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_local_address(ipv4, &address, NULL));
    ASSERT_TRUE(vmnl_net_address_make(types[1].wildcard, address.port, &address, NULL));
    listening = vmnl_net_socket_listener_listen(ipv6, &address, &error);
    EXPECT_EQ(listening, CURRENT_SYSTEM == SYSTEM_MACOS);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_SUCCESS : VMNL_NET_EADDRINUSE);
    vmnl_net_socket_listener_destroy(ipv6);
    vmnl_net_socket_listener_destroy(ipv4);
    vmnl_net_context_destroy(context);
}

UTEST(vmnl_net_socket_listener_listen, fails_when_port_listened_by_ipv6_listener)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketListener *ipv6 = create_listener(&types[1]);
    VmnlNetSocketListener *ipv4 = create_listener(&types[0]);
    VmnlNetAddress address;

    ASSERT_NE(context, NULL);
    ASSERT_NE(ipv6, NULL);
    ASSERT_NE(ipv4, NULL);
    ASSERT_TRUE(vmnl_net_address_make(types[1].wildcard, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_listen(ipv6, &address, NULL));
    ASSERT_TRUE(vmnl_net_socket_listener_local_address(ipv6, &address, NULL));
    ASSERT_TRUE(vmnl_net_address_make(types[0].wildcard, address.port, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_listener_listen(ipv4, &address, &error));
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_WINDOWS) ? VMNL_NET_EACCES : VMNL_NET_EADDRINUSE);
    vmnl_net_socket_listener_destroy(ipv4);
    vmnl_net_socket_listener_destroy(ipv6);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_listener_listen, fails_when_already_listening, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_listener_listen(utest_fixture->listener, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST(vmnl_net_socket_listener_listen, fails_with_ipv6_address_on_ipv4_listener)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketListener *listener = create_listener(&types[0]);
    VmnlNetAddress address;

    ASSERT_NE(context, NULL);
    ASSERT_NE(listener, NULL);
    ASSERT_TRUE(vmnl_net_address_make("::1", VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_listener_listen(listener, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EAFNOSUPPORT);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_listener_listen, listens_again_on_port_in_time_wait, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketStream *client = connect_client(utest_fixture->type, &utest_fixture->address);
    VmnlNetSocketStream *server;

    ASSERT_NE(client, NULL);
    server = accept_waiting(utest_fixture->listener, NULL, NULL);
    ASSERT_NE(server, NULL);
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_socket_listener_destroy(utest_fixture->listener);
    utest_fixture->listener = create_listener(utest_fixture->type);
    ASSERT_NE(utest_fixture->listener, NULL);
    EXPECT_TRUE(vmnl_net_socket_listener_listen(utest_fixture->listener, &utest_fixture->address, &error));
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
}

UTEST_I(vmnl_net_socket_listener_listen, accepts_null_error, NTYPES)
{
    VmnlNetSocketListener *listener = create_listener(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(listener, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    EXPECT_TRUE(vmnl_net_socket_listener_listen(listener, &address, NULL));
    vmnl_net_socket_listener_destroy(listener);
}

UTEST_I(vmnl_net_socket_listener_listen, fails_with_foreign_address, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketListener *other = create_listener(utest_fixture->type);
    VmnlNetAddress address;

    ASSERT_NE(other, NULL);
    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->foreign, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    EXPECT_FALSE(vmnl_net_socket_listener_listen(other, &address, &error));
    EXPECT_EQ(error, VMNL_NET_EADDRNOTAVAIL);
    vmnl_net_socket_listener_destroy(other);
}
