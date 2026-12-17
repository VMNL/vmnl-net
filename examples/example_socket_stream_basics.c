#include <vmnl/net/address.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/context.h>
#include <vmnl/net/error.h>
#include <vmnl/net/socket/listener.h>
#include <vmnl/net/socket/stream.h>

#include <stdio.h>
#include <string.h>

int main(void)
{
    VmnlNetError error;
    VmnlNetContext *context = vmnl_net_context_create(&error);

    if (context == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }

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

    // Listening binds the listener to the address.
    if (listener == NULL || vmnl_net_socket_listener_listen(listener, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // We then retrieve the port the system chose, which the client needs.
    if (vmnl_net_socket_listener_local_address(listener, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [listen]

    //! [connect]
    VmnlNetSocketStream *client = vmnl_net_socket_stream_create(VMNL_NET_SOCKET_STREAM_TCP, vmnl_net_address_version(&address), &error);

    // The socket never blocks, so the connect only starts the connection.
    if (client == NULL || vmnl_net_socket_stream_connect(client, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // Waiting for VMNL_NET_SOCKET_STREAM_CONNECTED without a time limit gives its result.
    if (vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, VMNL_NET_CLOCK_INF, &error) != VMNL_NET_SOCKET_STREAM_CONNECTED) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [connect]

    //! [accept]
    VmnlNetSocketStream *connection = NULL;

    // The listener becomes readable once a connection waits.
    if (vmnl_net_socket_listener_wait_for(listener, VMNL_NET_SOCKET_READABLE, VMNL_NET_NANOSECONDS_PER_SECOND, &error) == VMNL_NET_SOCKET_READABLE) {
        // NULL skips the address of the client.
        connection = vmnl_net_socket_listener_accept(listener, NULL, &error);
    }
    if (connection == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [accept]

    //! [send_bytes]
    const char payload[] = "hello";
    size_t payload_size = sizeof payload - 1;

    // We do not know how many bytes the stream will bring, so VMNL_NET_BUFFER_DYNAMIC, which grows, is the best choice here.
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, &error);

    // Like a flat buffer, a dynamic buffer only requires one view.
    VmnlNetBufferView view;
    size_t nviews = 1;

    // Making room for the payload and retrieving a view to write to.
    if (buffer == NULL || vmnl_net_buffer_prepare(buffer, payload_size, &view, &nviews, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_buffer_destroy(buffer);
        vmnl_net_socket_stream_destroy(connection);
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // Writing the payload, then committing it, making it ready to send.
    memcpy(view.data, payload, payload_size);
    vmnl_net_buffer_commit(buffer, payload_size, NULL);

    //! [retry_send]
    // A send drops the bytes sent from the buffer, and the ones left go out once the socket is writable again.
    while (vmnl_net_buffer_is_empty(buffer) == false) {
        vmnl_net_socket_stream_send(client, buffer, &error);
        if (error == VMNL_NET_EAGAIN) {
            vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_WRITABLE, VMNL_NET_NANOSECONDS_PER_SECOND, &error);
        }
        if (error != VMNL_NET_SUCCESS) {
            break;
        }
    }
    //! [retry_send]

    // Shutting down ends the stream after the bytes sent, so the server knows that nothing else comes.
    if (vmnl_net_buffer_is_empty(buffer) == false || vmnl_net_socket_stream_shutdown(client, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_buffer_destroy(buffer);
        vmnl_net_socket_stream_destroy(connection);
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }
    //! [send_bytes]

    //! [receive_bytes]
    // The sends emptied the buffer, so we receive into the same one, until the end of the stream, which gives 0 bytes with VMNL_NET_SUCCESS.
    while (vmnl_net_socket_stream_wait_for(connection, VMNL_NET_SOCKET_READABLE, VMNL_NET_NANOSECONDS_PER_SECOND, &error) == VMNL_NET_SOCKET_READABLE) {
        size_t nbytes = vmnl_net_socket_stream_receive(connection, buffer, &error);

        // The socket had nothing to read after all, so we wait again.
        if (error == VMNL_NET_EAGAIN) {
            continue;
        }
        if (nbytes == 0) {
            break;
        }
    }
    if (error != VMNL_NET_SUCCESS) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_buffer_destroy(buffer);
        vmnl_net_socket_stream_destroy(connection);
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // Each receive stored its bytes after the previous ones, so one view gives them all.
    nviews = 1;
    vmnl_net_buffer_data(buffer, 0, &view, &nviews);
    printf("%.*s\n", (int) view.size, (const char *) view.data); // hello
    //! [receive_bytes]

    vmnl_net_buffer_destroy(buffer);
    // The sockets go before the context they need.
    vmnl_net_socket_stream_destroy(connection);
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);

    return 0;
}
