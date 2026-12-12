#include "socket_datagram_tests.h"

static uint8_t pattern[VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1];
static uint8_t received[VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1];

/**
 * \brief Fills #pattern with bytes that do not repeat within 251, so a shifted or a cut datagram differs.
 */
static void fill_pattern(void)
{
    for (size_t it = 0; it < sizeof pattern; it++) {
        pattern[it] = (uint8_t) (it % 251);
    }
}

static VmnlNetBufferView max_views[VMNL_NET_SOCKET_MAX_VIEWS + 1];

DATAGRAM_PAIR_FIXTURE_I(vmnl_net_socket_datagram_send_to_views, types)

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_datagram_to_address, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[5] = {'h', 'e', 'l', 'l', 'o'};

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 5}, 1, &error), (size_t) 5);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hello"));
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_empty_datagram, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[1] = {0};

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 0}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, ""));
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_views_as_one_datagram, NTYPES)
{
    uint8_t bytes[5] = {'h', 'e', 'l', 'l', 'o'};
    VmnlNetBufferView views[2] = {{.data = bytes, .size = 3}, {.data = bytes + 3, .size = 2}};

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, views, 2, NULL), (size_t) 5);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hello"));
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, keeps_boundaries_between_datagrams, NTYPES)
{
    uint8_t bytes[5] = {'h', 'e', 'l', 'l', 'o'};

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 3}, 1, NULL), (size_t) 3);
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes + 3, .size = 2}, 1, NULL), (size_t) 2);
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "hel"));
    EXPECT_TRUE(datagram_equals(utest_fixture->receiver, "lo"));
}

UTEST(vmnl_net_socket_datagram_send_to_views, reaches_ipv4_peer_from_ipv6_socket)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketDatagram *sender = create(&types[1]);
    VmnlNetSocketDatagram *receiver = create(&types[0]);
    VmnlNetAddress receiver_address;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(context, NULL);
    ASSERT_NE(sender, NULL);
    ASSERT_NE(receiver, NULL);
    ASSERT_TRUE(bind_loopback(receiver, &types[0], &receiver_address));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(sender, &receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 2);
    EXPECT_EQ(error, VMNL_NET_SUCCESS);
    EXPECT_TRUE(datagram_equals(receiver, "hi"));
    vmnl_net_socket_datagram_destroy(sender);
    vmnl_net_socket_datagram_destroy(receiver);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, fails_with_broadcast_address_without_option_except_over_ipv6_on_windows, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketDatagram *unbound = create(utest_fixture->type);
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};
    bool sends = CURRENT_SYSTEM == SYSTEM_WINDOWS && utest_fixture->type->version == VMNL_NET_ADDRESS_IPV6;

    ASSERT_NE(unbound, NULL);
    ASSERT_TRUE(vmnl_net_address_make("255.255.255.255", 9, &address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(unbound, &address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (sends == true) ? (size_t) 2 : 0);
    EXPECT_EQ(error, (sends == true) ? VMNL_NET_SUCCESS : VMNL_NET_EACCES);
    vmnl_net_socket_datagram_destroy(unbound);
}

UTEST(vmnl_net_socket_datagram_send_to_views, fails_with_ipv6_address_on_ipv4_socket)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketDatagram *netsock = create(&types[0]);
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make("::1", 9, &address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(netsock, &address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAFNOSUPPORT);
    vmnl_net_socket_datagram_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST(vmnl_net_socket_datagram_send_to_views, fails_with_ipv6_wildcard_on_ipv4_socket)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetContext *context = vmnl_net_context_create(NULL);
    VmnlNetSocketDatagram *netsock = create(&types[0]);
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(context, NULL);
    ASSERT_NE(netsock, NULL);
    ASSERT_TRUE(vmnl_net_address_make(types[1].wildcard, 9, &address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(netsock, &address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EAFNOSUPPORT);
    vmnl_net_socket_datagram_destroy(netsock);
    vmnl_net_context_destroy(context);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, fails_when_connected, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EISCONN);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, fails_after_connect_to_closed_port, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetSocketDatagram *closed = create(utest_fixture->type);
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_NE(closed, NULL);
    ASSERT_TRUE(bind_loopback(closed, utest_fixture->type, &address));
    vmnl_net_socket_datagram_destroy(closed);
    ASSERT_TRUE(vmnl_net_socket_datagram_connect(utest_fixture->sender, &address, NULL));
    ASSERT_EQ(vmnl_net_socket_datagram_send_views(utest_fixture->sender, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, NULL), (size_t) 2);
    ASSERT_EQ(vmnl_net_socket_datagram_wait_for(utest_fixture->sender, VMNL_NET_SOCKET_READABLE, RECEIVE_TIMEOUT, NULL), VMNL_NET_SOCKET_READABLE);
    (void) vmnl_net_socket_datagram_connect(utest_fixture->sender, &utest_fixture->receiver_address, NULL);
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EISCONN);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, rejects_zero_views, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t bytes[2] = {'h', 'i'};

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 0, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, accepts_null_error, NTYPES)
{
    uint8_t bytes[2] = {'h', 'i'};

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, NULL), (size_t) 2);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_max_views, NTYPES)
{
    uint8_t byte = 'x';

    views_on_byte(max_views, VMNL_NET_SOCKET_MAX_VIEWS, &byte);
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, max_views, VMNL_NET_SOCKET_MAX_VIEWS, NULL), (size_t) VMNL_NET_SOCKET_MAX_VIEWS);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, fails_with_more_views_than_max, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    uint8_t byte = 'x';

    views_on_byte(max_views, VMNL_NET_SOCKET_MAX_VIEWS + 1, &byte);
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, max_views, VMNL_NET_SOCKET_MAX_VIEWS + 1, &error), (size_t) 0);
    EXPECT_EQ(error, VMNL_NET_EINVAL);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_to_wildcard_address_on_linux_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->wildcard, utest_fixture->receiver_address.port, &address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (CURRENT_SYSTEM == SYSTEM_LINUX) ? (size_t) 2 : 0);
    EXPECT_EQ(error, (CURRENT_SYSTEM == SYSTEM_LINUX) ? VMNL_NET_SUCCESS : (CURRENT_SYSTEM == SYSTEM_MACOS) ? VMNL_NET_EHOSTUNREACH
                                                                                                            : VMNL_NET_EADDRNOTAVAIL);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_to_port_zero_on_windows_and_over_ipv4_on_macos, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetAddress address;
    uint8_t bytes[2] = {'h', 'i'};
    bool sends = CURRENT_SYSTEM == SYSTEM_WINDOWS || (CURRENT_SYSTEM == SYSTEM_MACOS && utest_fixture->type->version == VMNL_NET_ADDRESS_IPV4);
    VmnlNetError refusal = (CURRENT_SYSTEM == SYSTEM_LINUX) ? VMNL_NET_EINVAL : VMNL_NET_EADDRNOTAVAIL;

    ASSERT_TRUE(vmnl_net_address_make(utest_fixture->type->loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL));
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &address, &(VmnlNetBufferView) {.data = bytes, .size = 2}, 1, &error), (sends == true) ? (size_t) 2 : 0);
    EXPECT_EQ(error, (sends == true) ? VMNL_NET_SUCCESS : refusal);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_datagrams_up_to_max_size, NTYPES)
{
    VmnlNetBufferViewSize sizes[] = {1, 1472, 9216, 9217, 16384, VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE};

    fill_pattern();
    for (size_t it = 0; it < sizeof sizes / sizeof sizes[0]; it++) {
        VmnlNetError error = UINT32_MAX;

        EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = pattern, .size = sizes[it]}, 1, &error), (size_t) sizes[it]);
        EXPECT_EQ(error, VMNL_NET_SUCCESS);
        EXPECT_EQ(receive_waiting(utest_fixture->receiver, &(VmnlNetBufferView) {.data = received, .size = sizeof received}, 1, NULL), (size_t) sizes[it]);
        EXPECT_EQ(memcmp(received, pattern, sizes[it]), 0);
    }
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, sends_max_size_in_several_views, NTYPES)
{
    VmnlNetBufferViewSize size = VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE;
    VmnlNetBufferView views[3] = {{.data = pattern, .size = 1000}, {.data = pattern + 1000, .size = size - 2000}, {.data = pattern + size - 1000, .size = 1000}};

    fill_pattern();
    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, views, 3, NULL), (size_t) size);
    EXPECT_EQ(receive_waiting(utest_fixture->receiver, &(VmnlNetBufferView) {.data = received, .size = sizeof received}, 1, NULL), (size_t) size);
    EXPECT_EQ(memcmp(received, pattern, size), 0);
}

UTEST_I(vmnl_net_socket_datagram_send_to_views, fails_above_max_size_over_ipv4_only, NTYPES)
{
    VmnlNetError error = UINT32_MAX;
    VmnlNetBufferViewSize size = VMNL_NET_SOCKET_DATAGRAM_MAX_SIZE + 1;
    bool ipv6 = utest_fixture->type->version == VMNL_NET_ADDRESS_IPV6;

    EXPECT_EQ(vmnl_net_socket_datagram_send_to_views(utest_fixture->sender, &utest_fixture->receiver_address, &(VmnlNetBufferView) {.data = pattern, .size = size}, 1, &error), (ipv6 == true) ? (size_t) size : 0);
    EXPECT_EQ(error, (ipv6 == true) ? VMNL_NET_SUCCESS : VMNL_NET_EMSGSIZE);
}
