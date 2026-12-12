#include <vmnl/net/clock.h>
#include <vmnl/net/context.h>
#include <vmnl/net/socket/listener.h>
#include <vmnl/net/socket/stream.h>

#include <stdio.h>

int main(void)
{
    //! [create_context]
    VmnlNetError error;
    VmnlNetContext *context = vmnl_net_context_create(&error);

    if (context == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }
    //! [create_context]

    //! [listen]
    VmnlNetAddress address;

    // VMNL_NET_ADDRESS_ANY_PORT lets the system choose a free port.
    if (vmnl_net_address_make("127.0.0.1", VMNL_NET_ADDRESS_ANY_PORT, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_context_destroy(context);
        return 1;
    }

    // The type picks TCP, and the address picks IPv4 or IPv6.
    VmnlNetSocketListener *listener = vmnl_net_socket_listener_create(VMNL_NET_SOCKET_LISTENER_TCP, vmnl_net_address_version(&address), &error);

    // Listening binds the listener to the address. We then retrieve the port the system chose.
    if (listener == NULL || vmnl_net_socket_listener_listen(listener, &address, &error) == false || vmnl_net_socket_listener_local_address(listener, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [listen]

    //! [connect]
    VmnlNetSocketStream *client = vmnl_net_socket_stream_create(VMNL_NET_SOCKET_STREAM_TCP, vmnl_net_address_version(&address), &error);

    // The socket never blocks, so the connect only starts the connection.
    // Waiting for VMNL_NET_SOCKET_STREAM_CONNECTED gives its result.
    if (client == NULL || vmnl_net_socket_stream_connect(client, &address, &error) == false || vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, VMNL_NET_NANOSECONDS_PER_SECOND, &error) != VMNL_NET_SOCKET_STREAM_CONNECTED) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [connect]

    //! [accept]
    VmnlNetSocketStream *server = NULL;

    // The listener becomes readable once a connection waits.
    if (vmnl_net_socket_listener_wait_for(listener, VMNL_NET_SOCKET_READABLE, VMNL_NET_NANOSECONDS_PER_SECOND, &error) == VMNL_NET_SOCKET_READABLE) {
        server = vmnl_net_socket_listener_accept(listener, NULL, &error);
    }
    if (server == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [accept]

    //! [send_bytes]
    //! [retry_send]
    VmnlNetBufferView view = {.data = (uint8_t *) "hello", .size = 5};
    size_t nbytes;

    // A send may take only part of the bytes, so we send the rest once the socket is writable again.
    while (view.size > 0 && vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_WRITABLE, VMNL_NET_NANOSECONDS_PER_SECOND, &error) == VMNL_NET_SOCKET_WRITABLE) {
        nbytes = vmnl_net_socket_stream_send_views(client, &view, 1, &error);
        if (error != VMNL_NET_SUCCESS && error != VMNL_NET_EAGAIN) {
            break;
        }
        view.data += nbytes;
        view.size -= (VmnlNetBufferViewSize) nbytes;
    }
    //! [retry_send]

    // Shutting down ends the stream after the bytes sent, so the server knows that nothing else comes.
    if (view.size > 0 || vmnl_net_socket_stream_shutdown(client, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(server);
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [send_bytes]

    //! [receive_bytes]
    uint8_t bytes[512];
    size_t nreceived = 0;

    view = (VmnlNetBufferView) {.data = bytes, .size = 512};

    // A receive may get only part of the bytes, so we receive until the end of the stream, which gives 0 bytes and VMNL_NET_SUCCESS, or until bytes is full, as an empty view gives 0 bytes too.
    while (view.size > 0 && vmnl_net_socket_stream_wait_for(server, VMNL_NET_SOCKET_READABLE, VMNL_NET_NANOSECONDS_PER_SECOND, &error) == VMNL_NET_SOCKET_READABLE) {
        nbytes = vmnl_net_socket_stream_receive_views(server, &view, 1, &error);
        if (nbytes == 0 && error != VMNL_NET_EAGAIN) {
            break;
        }
        view.data += nbytes;
        view.size -= (VmnlNetBufferViewSize) nbytes;
        nreceived += nbytes;
    }
    if (error != VMNL_NET_SUCCESS) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(server);
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    printf("%.*s\n", (int) nreceived, (const char *) bytes); // hello
    //! [receive_bytes]

    //! [destroy_socket]
    // The sockets go before the context they need.
    vmnl_net_socket_stream_destroy(server);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);
    //! [destroy_socket]

    return 0;
}
