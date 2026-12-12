#include <vmnl/net/buffer.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/context.h>
#include <vmnl/net/socket/listener.h>
#include <vmnl/net/socket/stream.h>

#include <stdio.h>

int main(int argc, char *const argv[])
{
    VmnlNetContext *context = NULL;
    VmnlNetBuffer *buffer = NULL;
    VmnlNetSocketListener *listener = NULL;
    VmnlNetSocketStream *client = NULL;
    VmnlNetAddress address;
    VmnlNetError error;

    (void) argc;
    // A listener on VMNL_NET_ADDRESS_ANY accepts IPv4 and IPv6 clients on every interface.
    if (vmnl_net_address_make(VMNL_NET_ADDRESS_ANY, 4242, &address, &error) == false) {
        fprintf(stderr, "%s: could not create address: %s\n", argv[0], vmnl_net_error_as_string(error));
        goto error_handling;
    }
    // A dynamic buffer gets its memory from the first receive.
    buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, &error);
    if (buffer == NULL) {
        fprintf(stderr, "%s: could not create buffer: %s\n", argv[0], vmnl_net_error_as_string(error));
        goto error_handling;
    }
    context = vmnl_net_context_create(&error);
    if (context == NULL) {
        fprintf(stderr, "%s: could not create context: %s\n", argv[0], vmnl_net_error_as_string(error));
        goto error_handling;
    }
    listener = vmnl_net_socket_listener_create(VMNL_NET_SOCKET_LISTENER_TCP, vmnl_net_address_version(&address), &error);
    if (listener == NULL || vmnl_net_socket_listener_listen(listener, &address, &error) == false) {
        fprintf(stderr, "%s: could not listen: %s\n", argv[0], vmnl_net_error_as_string(error));
        goto error_handling;
    }
    for (;;) {
        if (vmnl_net_socket_listener_wait_for(listener, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, &error) != VMNL_NET_SOCKET_READABLE) {
            fprintf(stderr, "%s: could not wait for connections: %s\n", argv[0], vmnl_net_error_as_string(error));
            goto error_handling;
        }
        client = vmnl_net_socket_listener_accept(listener, NULL, &error);
        if (client == NULL) {
            fprintf(stderr, "%s: could not accept client: %s\n", argv[0], vmnl_net_error_as_string(error));
            continue;
        }
        //! [echo_bytes]
        // After a readable wait, 0 bytes means the end of the stream or a failure.
        while (vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, &error) == VMNL_NET_SOCKET_READABLE) {
            if (vmnl_net_socket_stream_receive(client, buffer, &error) == 0) {
                break;
            }
            // A send may leave bytes in the buffer, which go out once the socket is writable. The send of an empty buffer gives 0 bytes, which ends the loop.
            while (vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_WRITABLE, VMNL_NET_CLOCK_INF, &error) == VMNL_NET_SOCKET_WRITABLE) {
                if (vmnl_net_socket_stream_send(client, buffer, &error) == 0) {
                    break;
                }
            }
        }
        //! [echo_bytes]
        // With no received byte left unread, the system sends the bytes it holds, then ends the stream.
        vmnl_net_socket_stream_destroy(client);
        // The bytes this client did not take must not go to the next one.
        vmnl_net_buffer_clear(buffer);
    }
error_handling:
    vmnl_net_buffer_destroy(buffer);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);
    return error != VMNL_NET_SUCCESS;
}
