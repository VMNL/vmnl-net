#include <vmnl/net/address.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/context.h>
#include <vmnl/net/error.h>
#include <vmnl/net/socket/listener.h>
#include <vmnl/net/socket/stream.h>

#include <stdio.h>

int main(void)
{
    VmnlNetError error;
    VmnlNetContext *context = vmnl_net_context_create(&error);

    if (context == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }

    VmnlNetAddress address;

    // A listener on VMNL_NET_ADDRESS_ANY accepts IPv4 and IPv6 clients on every interface.
    if (vmnl_net_address_make(VMNL_NET_ADDRESS_ANY, 4242, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_context_destroy(context);
        return 1;
    }

    VmnlNetSocketListener *listener = vmnl_net_socket_listener_create(VMNL_NET_SOCKET_LISTENER_TCP, vmnl_net_address_version(&address), &error);

    if (listener == NULL || vmnl_net_socket_listener_listen(listener, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // A dynamic buffer gets its memory from the first receive.
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, &error);

    if (buffer == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_listener_destroy(listener);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // The server serves one client at a time, until a wait of the listener fails.
    while (vmnl_net_socket_listener_wait_for(listener, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, &error) == VMNL_NET_SOCKET_READABLE) {
        VmnlNetSocketStream *connection = vmnl_net_socket_listener_accept(listener, NULL, &error);

        if (connection == NULL) {
            fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
            continue;
        }
        //! [echo_bytes]
        while (vmnl_net_socket_stream_wait_for(connection, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, &error) == VMNL_NET_SOCKET_READABLE) {
            size_t nbytes = vmnl_net_socket_stream_receive(connection, buffer, &error);

            // The socket had nothing to read after all, so we wait again.
            if (error == VMNL_NET_EAGAIN) {
                continue;
            }
            // 0 bytes means the end of the stream or a failure.
            if (nbytes == 0) {
                break;
            }

            // A send drops the bytes sent from the buffer, and the ones left go out once the socket is writable again.
            while (vmnl_net_buffer_is_empty(buffer) == false) {
                vmnl_net_socket_stream_send(connection, buffer, &error);
                if (error == VMNL_NET_EAGAIN) {
                    vmnl_net_socket_stream_wait_for(connection, VMNL_NET_SOCKET_WRITABLE, VMNL_NET_CLOCK_INF, &error);
                }
                if (error != VMNL_NET_SUCCESS) {
                    break;
                }
            }
        }
        //! [echo_bytes]
        // As every received byte was read, the system sends the bytes it holds, then ends the stream, instead of resetting the connection.
        vmnl_net_socket_stream_destroy(connection);
        // The bytes this client did not take must not go to the next one.
        vmnl_net_buffer_clear(buffer);
    }
    fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
    vmnl_net_buffer_destroy(buffer);
    vmnl_net_socket_listener_destroy(listener);
    vmnl_net_context_destroy(context);
    return 1;
}
