#include <vmnl/net/address.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/context.h>
#include <vmnl/net/error.h>
#include <vmnl/net/socket/stream.h>

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    VmnlNetError error;
    VmnlNetContext *context = vmnl_net_context_create(&error);

    if (context == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }

    VmnlNetAddress address;

    // The server is at the IP address given as argument, or on the host itself, on the port of the echo examples.
    if (vmnl_net_address_make(argc > 1 ? argv[1] : "127.0.0.1", 4242, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_context_destroy(context);
        return 1;
    }

    VmnlNetSocketStream *client = vmnl_net_socket_stream_create(VMNL_NET_SOCKET_STREAM_TCP, vmnl_net_address_version(&address), &error);

    // The socket never blocks, so the connect only starts the connection.
    if (client == NULL || vmnl_net_socket_stream_connect(client, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // Without a time limit, the wait gives the result of the connection, or VMNL_NET_ETIMEDOUT once the system gives up.
    if (vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_STREAM_CONNECTED, VMNL_NET_CLOCK_INF, &error) != VMNL_NET_SOCKET_STREAM_CONNECTED) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_context_destroy(context);
        return 1;
    }

    // A dynamic buffer gets its memory from the first line.
    VmnlNetBuffer *buffer = vmnl_net_buffer_create(VMNL_NET_BUFFER_DYNAMIC, 0, &error);

    if (buffer == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_stream_destroy(client);
        vmnl_net_context_destroy(context);
        return 1;
    }

    char line[512];

    // Each line typed goes to the server, until the end of the input, which Ctrl+D gives on macOS and Linux, and Ctrl+Z then Enter on Windows.
    while (fgets(line, sizeof line, stdin) != NULL) {
        size_t line_size = strlen(line);
        VmnlNetBufferView view = {0};
        size_t nviews = 1;

        // Making room for the line, then writing and committing it.
        if (vmnl_net_buffer_prepare(buffer, line_size, &view, &nviews, &error) == false) {
            break;
        }
        memcpy(view.data, line, line_size);
        vmnl_net_buffer_commit(buffer, line_size, NULL);

        // A send drops the bytes sent from the buffer, and the ones left go out once the socket is writable again.
        while (vmnl_net_buffer_is_empty(buffer) == false) {
            vmnl_net_socket_stream_send(client, buffer, &error);
            if (error == VMNL_NET_EAGAIN) {
                vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_WRITABLE, VMNL_NET_CLOCK_INF, &error);
            }
            if (error != VMNL_NET_SUCCESS) {
                break;
            }
        }
        if (error != VMNL_NET_SUCCESS) {
            break;
        }

        // The server sends the line back, maybe over several receives, so we receive until all its bytes came.
        while (vmnl_net_buffer_size(buffer) < line_size) {
            if (vmnl_net_socket_stream_wait_for(client, VMNL_NET_SOCKET_READABLE, VMNL_NET_CLOCK_INF, &error) != VMNL_NET_SOCKET_READABLE) {
                break;
            }

            size_t nbytes = vmnl_net_socket_stream_receive(client, buffer, &error);

            // The socket had nothing to read after all, so we wait again.
            if (error == VMNL_NET_EAGAIN) {
                continue;
            }
            if (nbytes == 0) {
                break;
            }
        }
        if (error != VMNL_NET_SUCCESS) {
            break;
        }

        // Without an error, a line that is not whole means that the server ended the stream.
        if (vmnl_net_buffer_size(buffer) < line_size) {
            fprintf(stderr, "The server ended the stream\n");
            vmnl_net_buffer_destroy(buffer);
            vmnl_net_socket_stream_destroy(client);
            vmnl_net_context_destroy(context);
            return 1;
        }

        // Printing the line, then dropping it to make room for the next one.
        nviews = 1;
        vmnl_net_buffer_data(buffer, 0, &view, &nviews);
        fwrite(view.data, 1, view.size, stdout);
        vmnl_net_buffer_clear(buffer);
    }

    // The loop also ends on a failure, and error still holds its code.
    if (error != VMNL_NET_SUCCESS) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
    }
    vmnl_net_buffer_destroy(buffer);
    // Destroying the socket ends the stream, so the server serves its next client.
    vmnl_net_socket_stream_destroy(client);
    vmnl_net_context_destroy(context);
    return error != VMNL_NET_SUCCESS;
}
