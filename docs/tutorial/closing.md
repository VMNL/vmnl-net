# Closing a connection {#getting_started_closing}

> Last update: December 17, 2026

A datagram socket has no connection, so the program only destroys it.
A stream socket has a connection, which the program ends with a shutdown, a destroy, or both.
This chapter follows \ref example_socket_stream_basics.c, \ref example_socket_stream_echo.c and \ref example_socket_stream_client.c.

| Call | The peer receives | Usage |
|------|-------------------|-------|
| vmnl_net_socket_stream_shutdown() | The bytes sent, then the end of the stream, while the socket still receives | The program has nothing else to send, but waits for an answer |
| vmnl_net_socket_stream_destroy() | The bytes not sent yet, then the end of the stream, or a reset while received bytes are still unread | The program is done with the connection |

A reset drops the connection, and a receive of the peer then fails with `VMNL_NET_ECONNRESET`.
On macOS, the peer may only see it after its next send, as the \ref SocketStream page details.
vmnl_net_socket_stream_abort() destroys a socket with a reset on purpose, and drops the bytes not sent yet.

## Stop sending

A shutdown tells the peer that nothing else comes after the bytes sent.
It works like closing the write end of a Unix pipe, except that the socket still receives.
A shutdown needs a connected socket, so a client shuts down only after the wait for `VMNL_NET_SOCKET_STREAM_CONNECTED`.

\ref example_socket_stream_basics.c runs a server and a client in one program.
Its client sends `hello`, then shuts down, so its server receives until the end of the stream.
A buffer that still holds bytes means that an error stopped the send loop before all the bytes left.

\dontinclude example_socket_stream_basics.c
\skip Shutting down ends the stream
\until return 1;
\line }

## Receive the end of the stream

The end of a stream gives 0 bytes with `VMNL_NET_SUCCESS`, and a failure gives 0 bytes with another code.
The echo server is done with its client in both cases, so it leaves its receive loop.

\dontinclude example_socket_stream_echo.c
\skip 0 bytes means the end
\until }

The client waits for a whole line, so it reads the error code to tell a failure from a server that ended the stream too early.

\dontinclude example_socket_stream_client.c
\skip The server sends the line back
\skip if (error != VMNL_NET_SUCCESS)
\until return 1;
\line }

## Destroy the socket

A destroy lets the system send the bytes not sent yet, then ends the stream.
The system can reset the connection instead while received bytes are still unread, so the echo server reads every byte before it destroys its client.

\dontinclude example_socket_stream_echo.c
\skip As every received byte
\until vmnl_net_socket_stream_destroy

The client destroys its socket once the input ends, so the server serves its next client.
The sockets go before the context, as \ref getting_started_context shows.

\dontinclude example_socket_stream_client.c
\skip Destroying the socket ends
\until vmnl_net_context_destroy

## After a failure

After a failed connection or a reset, the calls give the answer of the system, which differs from one system to another.
The program then destroys the socket, and connects a new one.

Previous: \ref getting_started_timers \n
Next: \ref getting_started_two_programs
