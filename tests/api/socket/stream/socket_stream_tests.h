/**
 * \file socket_stream_tests.h
 * \brief Fixtures and helpers of the stream and listener socket tests.
 */

#ifndef VMNL_NET_SOCKET_STREAM_TESTS_H
#define VMNL_NET_SOCKET_STREAM_TESTS_H

#include <vmnl/net/allocator.h>
#include <vmnl/net/context.h>
#include <vmnl/net/socket/listener.h>

#include "api/socket/socket_tests.h"
#include "socket/stream/socket_stream_internal.h"
#include "socket/system/socket_system_internal.h"

#include "utest.h"

#define NTYPES          2 /*!< Elements of #types, the count of UTEST_I. */
#define REFUSAL_TIMEOUT (5 * VMNL_NET_NANOSECONDS_PER_SECOND) /*!< Time a test waits for a refused connection, which Windows reports after about 2 seconds. */
#define FOREIGN_PORT    9 /*!< Port of the address that no host owns, where a connection stays in progress. */
#define CONNECT_TIMEOUT VMNL_NET_NANOSECONDS_PER_SECOND /*!< Time a helper waits for a connection or for bytes, as the system may deliver them later. */
#define MILLISECOND     (VMNL_NET_NANOSECONDS_PER_SECOND / VMNL_NET_MILLISECONDS_PER_SECOND) /*!< Nanoseconds in a millisecond. */
#define FILL_ATTEMPTS   10 /*!< Waits a test makes on a full send buffer, filling it again while room comes back, as the system may drain it after the send that failed. */

/**
 * \brief Listener type under test, with the stream type it accepts and its addresses.
 */
struct StreamType {
    VmnlNetSocketListenerType listener; /*!< Type of the listener. */
    VmnlNetSocketStreamType stream; /*!< Type of the stream sockets it accepts. */
    VmnlNetAddressVersion version; /*!< IP version of the sockets. */
    const char *loopback; /*!< Loopback address of the version, as text. */
    const char *foreign; /*!< Address of the version kept for the documentation, which no host owns, as text. */
    const char *wildcard; /*!< Address of every interface of the version, as text. */
};

/**
 * \brief Types under test, one per IP version.
 */
static const struct StreamType types[NTYPES] = {
    {VMNL_NET_SOCKET_LISTENER_TCP, VMNL_NET_SOCKET_STREAM_TCP, VMNL_NET_ADDRESS_IPV4, "127.0.0.1", "192.0.2.1", "0.0.0.0"},
    {VMNL_NET_SOCKET_LISTENER_TCP, VMNL_NET_SOCKET_STREAM_TCP, VMNL_NET_ADDRESS_IPV6, "::1", "2001:db8::1", "::"},
};

/**
 * \brief Operations of a type without any option, for the cases no real type triggers.
 */
static const struct VmnlNetSocketStreamOps unsupported_ops = {0};

/**
 * \brief Creates a listener of a type.
 * \param type Type to create.
 * \return Created listener, NULL on failure.
 */
static inline VmnlNetSocketListener *create_listener(const struct StreamType *type)
{
    return vmnl_net_socket_listener_create(type->listener, type->version, NULL);
}

/**
 * \brief Creates a stream socket of a type.
 * \param type Type to create.
 * \return Created socket, NULL on failure.
 */
static inline VmnlNetSocketStream *create_stream(const struct StreamType *type)
{
    return vmnl_net_socket_stream_create(type->stream, type->version, NULL);
}

/**
 * \brief Makes a listener listen on the loopback address of its type, on a port the system chooses.
 * \param listener Listener to listen on.
 * \param type Type of \p listener.
 * \param address Address listened on, with the port chosen.
 * \return true on success, false otherwise.
 */
static inline bool listen_loopback(VmnlNetSocketListener *listener, const struct StreamType *type, VmnlNetAddress *address)
{
    return vmnl_net_address_make(type->loopback, VMNL_NET_ADDRESS_ANY_PORT, address, NULL) == true && vmnl_net_socket_listener_listen(listener, address, NULL) == true && vmnl_net_socket_listener_local_address(listener, address, NULL) == true;
}

/**
 * \brief Starts the connection of a new stream socket to an address.
 * \param type Type of the socket.
 * \param address Address to connect to.
 * \return Connecting socket, NULL on failure.
 */
static inline VmnlNetSocketStream *connect_client(const struct StreamType *type, const VmnlNetAddress *address)
{
    VmnlNetSocketStream *client = create_stream(type);

    if (client != NULL && vmnl_net_socket_stream_connect(client, address, NULL) == false) {
        vmnl_net_socket_stream_destroy(client);
        return NULL;
    }
    return client;
}

/**
 * \brief Starts the connection of a new IPv4 stream socket to an address that no host owns, where it stays in progress.
 * \return Connecting socket, NULL on failure.
 */
static inline VmnlNetSocketStream *connect_foreign(void)
{
    VmnlNetAddress address;

    if (vmnl_net_address_make(types[0].foreign, FOREIGN_PORT, &address, NULL) == false) {
        return NULL;
    }
    return connect_client(&types[0], &address);
}

/**
 * \brief Accepts a connection once a listener has one waiting.
 * \param listener Listener to accept on.
 * \param address Address of the peer, nullable.
 * \param error Error code of the accept, nullable.
 * \return Accepted socket, NULL on failure.
 */
static inline VmnlNetSocketStream *accept_waiting(VmnlNetSocketListener *listener, VmnlNetAddress *address, VmnlNetError *error)
{
    (void) vmnl_net_socket_listener_wait_for(listener, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    return vmnl_net_socket_listener_accept(listener, address, error);
}

/**
 * \brief Connects a stream socket to an address and waits until the connection completes.
 * \param netsock Socket to connect.
 * \param address Address to connect to.
 * \return true if the connection completed within #CONNECT_TIMEOUT, false otherwise.
 */
static inline bool connect_waiting(VmnlNetSocketStream *netsock, const VmnlNetAddress *address)
{
    return vmnl_net_socket_stream_connect(netsock, address, NULL) == true && vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, CONNECT_TIMEOUT, NULL) == VMNL_NET_SOCKET_STREAM_CONNECTED;
}

/**
 * \brief Starts a connection to a port that a listener just left, and waits until the system refuses it, without reading its error.
 * \param netsock Socket to connect.
 * \param type Type of \p netsock.
 * \return true if the connection started and the socket became writable within #REFUSAL_TIMEOUT, false otherwise.
 */
static inline bool connect_to_closed_port(VmnlNetSocketStream *netsock, const struct StreamType *type)
{
    VmnlNetSocketListener *closed = create_listener(type);
    VmnlNetAddress address;

    if (closed == NULL || listen_loopback(closed, type, &address) == false) {
        vmnl_net_socket_listener_destroy(closed);
        return false;
    }
    vmnl_net_socket_listener_destroy(closed);
    return vmnl_net_socket_stream_connect(netsock, &address, NULL) == true && vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_WRITABLE, REFUSAL_TIMEOUT, NULL) == VMNL_NET_SOCKET_WRITABLE;
}

/**
 * \brief Sends a string, without its null byte.
 * \param netsock Socket to send on.
 * \param bytes String to send.
 * \return true if the whole string is sent, false otherwise.
 */
static inline bool send_text(VmnlNetSocketStream *netsock, const char *bytes)
{
    size_t nbytes = strlen(bytes);
    VmnlNetBufferView view = {.data = (uint8_t *) bytes, .size = (VmnlNetBufferViewSize) nbytes};
    VmnlNetError error = UINT32_MAX;

    return vmnl_net_socket_stream_send_views(netsock, &view, 1, &error) == nbytes && error == VMNL_NET_SUCCESS;
}

/**
 * \brief Sends bytes until the system's send buffer is full.
 * \param netsock Socket to send on.
 * \param error Error code of the last send.
 * \return Number of bytes sent.
 */
static inline size_t send_until_full(VmnlNetSocketStream *netsock, VmnlNetError *error)
{
    static uint8_t bytes[65536];
    size_t nsent = 0;
    size_t nbytes = 1;

    while (nbytes != 0) {
        nbytes = vmnl_net_socket_stream_send_views(netsock, &(VmnlNetBufferView) {.data = bytes, .size = sizeof bytes}, 1, error);
        nsent += nbytes;
    }
    return nsent;
}

/**
 * \brief Waits at once for events on a socket whose send buffer is full, filling it again while room came back, #FILL_ATTEMPTS times at most.
 * \param netsock Socket to wait for, with a full send buffer.
 * \param events Events to wait for.
 * \param error Error code of the last wait.
 * \return Events of the last wait.
 */
static inline VmnlNetSocketEvents wait_for_full_buffer(VmnlNetSocketStream *netsock, VmnlNetSocketEvents events, VmnlNetError *error)
{
    VmnlNetSocketEvents ready = vmnl_net_socket_stream_wait_for(netsock, events, 0, error);

    for (int it = 1; it < FILL_ATTEMPTS && (ready & (VMNL_NET_SOCKET_WRITABLE | VMNL_NET_SOCKET_STREAM_CONNECTED)) != 0; it++) {
        (void) send_until_full(netsock, NULL);
        ready = vmnl_net_socket_stream_wait_for(netsock, events, 0, error);
    }
    return ready;
}

/**
 * \brief Waits for bytes for #CONNECT_TIMEOUT at most, then receives them and compares them to a string.
 * \param netsock Socket to receive from.
 * \param bytes Expected string, without its null byte.
 * \return true if the bytes received match \p bytes, false otherwise.
 */
static inline bool receive_equals(VmnlNetSocketStream *netsock, const char *bytes)
{
    uint8_t received[64];
    VmnlNetError error = UINT32_MAX;
    size_t nbytes;

    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    nbytes = vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = 64}, 1, &error);
    return error == VMNL_NET_SUCCESS && nbytes == strlen(bytes) && memcmp(received, bytes, nbytes) == 0;
}

/**
 * \brief Waits for the end of the stream for #CONNECT_TIMEOUT at most, then receives it.
 * \param netsock Socket to receive from.
 * \return true if the receive gives the end of the stream, false otherwise.
 */
static inline bool receive_end(VmnlNetSocketStream *netsock)
{
    uint8_t received[8];
    VmnlNetError error = UINT32_MAX;

    (void) vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
    return vmnl_net_socket_stream_receive_views(netsock, &(VmnlNetBufferView) {.data = received, .size = 8}, 1, &error) == 0 && error == VMNL_NET_SUCCESS;
}

/**
 * \brief Aborts a socket, then waits for #CONNECT_TIMEOUT at most until its peer sees the reset.
 * \param netsock Socket to abort, destroyed.
 * \param peer Peer of \p netsock.
 */
static inline void abort_waiting(VmnlNetSocketStream *netsock, VmnlNetSocketStream *peer)
{
    vmnl_net_socket_stream_abort(netsock);
    (void) vmnl_net_socket_stream_wait_for(peer, VMNL_NET_SOCKET_READABLE, CONNECT_TIMEOUT, NULL);
}

/**
 * \brief Shuts down both ends of a connection, then waits for #CONNECT_TIMEOUT at most until a socket receives the end of the stream.
 * \param netsock Socket that receives the end of the stream.
 * \param peer Peer of \p netsock.
 * \return true if both shutdowns succeed and \p netsock receives the end of the stream, false otherwise.
 */
static inline bool shutdown_both(VmnlNetSocketStream *netsock, VmnlNetSocketStream *peer)
{
    return vmnl_net_socket_stream_shutdown(netsock, NULL) == true && vmnl_net_socket_stream_shutdown(peer, NULL) == true && receive_end(netsock) == true;
}

/**
 * \brief Declares the fixture of a UTEST_I suite: a context and the type at the index of the test.
 */
#define CONTEXT_FIXTURE_I(SUITE, TYPES)                         \
    struct SUITE {                                              \
        const struct StreamType *type;                          \
        VmnlNetContext *context;                                \
    };                                                          \
                                                                \
    UTEST_I_SETUP(SUITE)                                        \
    {                                                           \
        utest_fixture->type = &TYPES[utest_index];              \
        utest_fixture->context = vmnl_net_context_create(NULL); \
        ASSERT_NE(utest_fixture->context, NULL);                \
    }                                                           \
                                                                \
    UTEST_I_TEARDOWN(SUITE)                                     \
    {                                                           \
        (void) utest_result;                                    \
        (void) utest_index;                                     \
        vmnl_net_allocator_set(malloc, realloc, free);          \
        vmnl_net_context_destroy(utest_fixture->context);       \
    }

/**
 * \brief Declares the fixture of a UTEST_I suite: a context, and a listener of the type at the index of the test, listening on the loopback address on a port the system chooses.
 */
#define LISTENER_FIXTURE_I(SUITE, TYPES)                                                                     \
    struct SUITE {                                                                                           \
        const struct StreamType *type;                                                                       \
        VmnlNetContext *context;                                                                             \
        VmnlNetSocketListener *listener;                                                                     \
        VmnlNetAddress address;                                                                              \
    };                                                                                                       \
                                                                                                             \
    UTEST_I_SETUP(SUITE)                                                                                     \
    {                                                                                                        \
        utest_fixture->type = &TYPES[utest_index];                                                           \
        utest_fixture->context = vmnl_net_context_create(NULL);                                              \
        ASSERT_NE(utest_fixture->context, NULL);                                                             \
        utest_fixture->listener = create_listener(utest_fixture->type);                                      \
        ASSERT_NE(utest_fixture->listener, NULL);                                                            \
        ASSERT_TRUE(listen_loopback(utest_fixture->listener, utest_fixture->type, &utest_fixture->address)); \
    }                                                                                                        \
                                                                                                             \
    UTEST_I_TEARDOWN(SUITE)                                                                                  \
    {                                                                                                        \
        (void) utest_result;                                                                                 \
        (void) utest_index;                                                                                  \
        vmnl_net_allocator_set(malloc, realloc, free);                                                       \
        vmnl_net_socket_listener_destroy(utest_fixture->listener);                                           \
        vmnl_net_context_destroy(utest_fixture->context);                                                    \
    }

/**
 * \brief Declares the fixture of a UTEST_I suite: a context, a listener of the type at the index of the test, a client connected to it and the server socket it accepted.
 * \remark The teardown aborts both sockets, as the system keeps the port of a closed connection busy for a while.
 */
#define CONNECTION_FIXTURE_I(SUITE, TYPES)                                                                   \
    struct SUITE {                                                                                           \
        const struct StreamType *type;                                                                       \
        VmnlNetContext *context;                                                                             \
        VmnlNetSocketListener *listener;                                                                     \
        VmnlNetAddress address;                                                                              \
        VmnlNetSocketStream *client;                                                                         \
        VmnlNetSocketStream *server;                                                                         \
    };                                                                                                       \
                                                                                                             \
    UTEST_I_SETUP(SUITE)                                                                                     \
    {                                                                                                        \
        utest_fixture->type = &TYPES[utest_index];                                                           \
        utest_fixture->context = vmnl_net_context_create(NULL);                                              \
        ASSERT_NE(utest_fixture->context, NULL);                                                             \
        utest_fixture->listener = create_listener(utest_fixture->type);                                      \
        ASSERT_NE(utest_fixture->listener, NULL);                                                            \
        ASSERT_TRUE(listen_loopback(utest_fixture->listener, utest_fixture->type, &utest_fixture->address)); \
        utest_fixture->client = create_stream(utest_fixture->type);                                          \
        ASSERT_NE(utest_fixture->client, NULL);                                                              \
        ASSERT_TRUE(connect_waiting(utest_fixture->client, &utest_fixture->address));                        \
        utest_fixture->server = accept_waiting(utest_fixture->listener, NULL, NULL);                         \
        ASSERT_NE(utest_fixture->server, NULL);                                                              \
    }                                                                                                        \
                                                                                                             \
    UTEST_I_TEARDOWN(SUITE)                                                                                  \
    {                                                                                                        \
        (void) utest_result;                                                                                 \
        (void) utest_index;                                                                                  \
        vmnl_net_allocator_set(malloc, realloc, free);                                                       \
        vmnl_net_socket_stream_abort(utest_fixture->server);                                                 \
        vmnl_net_socket_stream_abort(utest_fixture->client);                                                 \
        vmnl_net_socket_listener_destroy(utest_fixture->listener);                                           \
        vmnl_net_context_destroy(utest_fixture->context);                                                    \
    }

#endif /* !VMNL_NET_SOCKET_STREAM_TESTS_H */
