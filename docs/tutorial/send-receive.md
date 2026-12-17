# Sending and receiving {#getting_started_send_receive}

> Last update: December 17, 2026

A send gives bytes to the system, which carries them to the peer.
A receive takes the bytes that the system holds for the socket.
A call that would wait fails with `VMNL_NET_EAGAIN`, and the program waits for the socket, as \ref getting_started_waiting explains.
A send that succeeds only means that the system took the bytes.
Only a reply of the peer shows that they arrived.
This chapter follows \ref example_socket_datagram_basics.c, then the client and the server of \ref example_socket_stream_client.c and \ref example_socket_stream_echo.c.

## Choose between a buffer and views

Each send and each receive exists in two versions.
One takes a buffer of \ref getting_started_buffers, and the other one, whose name ends in `_views`, takes views of any memory of the program.

| | With a buffer | With views |
|-|---------------|------------|
| Place of the bytes | A buffer of the library | Any memory, like an array of the program |
| After a send that took part of the bytes | The buffer keeps the rest for the next send | The program moves its views past the bytes sent |
| After a receive | The buffer stores the bytes after the ones it holds | The program moves its views to receive more bytes |
| Usage | A stream, or bytes kept between calls | A datagram, or bytes that the program already holds |

The examples use views for the datagrams, which go out and come in whole, and a buffer for the streams.

## Send a datagram

A datagram is sent whole or not at all, so a view of the bytes is enough.
The functions take an array of views with its length, so one call can send bytes from several places, and the example passes one view.

\dontinclude example_socket_datagram_basics.c
\skipline VmnlNetBufferView view

The sender has no peer, so vmnl_net_socket_datagram_send_to_views() takes the address of the receiver.
A large datagram is split into fragments on the way, and the loss of one fragment loses the whole datagram.
The \ref SocketDatagram page gives the size that crosses most networks.

\skip A datagram is sent whole
\until return 1;
\line }

The example gives up on any failure, even `VMNL_NET_EAGAIN`, which a full send buffer gives.
A program that sends often waits until the socket is writable, then sends again.

## Receive a datagram

The receive writes into a view of an array, and gives the address of the sender.

\skip uint8_t bytes[512]
\until size_t nbytes

A receive with nothing to read fails with `VMNL_NET_EAGAIN`.
The program waits until the socket is readable, then receives, and waits again when the receive found nothing.
Linux can report a socket readable for a datagram that it then drops, like one with a wrong checksum.

\skip The socket never blocks
\until break;
\line }
\line }

The number of bytes alone does not tell an empty datagram from a failure, so the program reads the error code.

\until return 1;
\line }

| Result | Meaning | Next step |
|--------|---------|-----------|
| Bytes, with `VMNL_NET_SUCCESS` | A datagram arrived | Use it |
| 0 bytes, with `VMNL_NET_SUCCESS` | An empty datagram arrived | Use it, as it is a datagram too |
| 0 bytes, with `VMNL_NET_EAGAIN` | Nothing to read yet | Wait, then receive again |
| 0 bytes, with `VMNL_NET_EMSGSIZE` | The datagram was larger than the view, which holds its start while its end is lost | Size the views for the largest datagram expected |
| 0 bytes, with another code | The receive failed | Read the \ref Error page |

The address of the sender is where a reply goes.

\until printf

## Send on a stream

A stream socket sends bytes, and keeps no boundary between two sends.
A send may take only part of the bytes, or none with `VMNL_NET_EAGAIN` when the send buffer of the system is full.

The client sends each line typed, from a dynamic buffer that it creates once.

\dontinclude example_socket_stream_client.c
\skip A dynamic buffer gets
\until VmnlNetBuffer *buffer

It writes the line into this buffer, as \ref getting_started_buffers shows.

\skip char line[512]
\until vmnl_net_buffer_commit

A send then drops the bytes sent from the buffer, so the client sends until the buffer is empty, and waits until the socket is writable when the send buffer of the system is full.

\skip A send drops the bytes sent
\until break;
\line }
\line }

### Send once or in a loop

A single send is enough for a datagram, as it is sent whole or not at all.
On a stream, a single send usually takes a few bytes like `hello` whole, so a program without a loop seems to work.
Once it sends more bytes than the send buffer of the system can take, or its peer reads slowly, a part of the bytes never leaves, and the peer receives a message cut short.

The loop sends until no byte is left, and the program does nothing else in the meantime.
A program that serves several clients sends once per turn of its own loop instead, and the buffer keeps the rest for the next turn.

## Receive on a stream

A receive may get part of a send, or the bytes of several sends, so the program receives until it has what it waits for.
The server sends the line back, so the client receives into the same buffer until the whole line came.

\skip The server sends the line back
\until if (nbytes == 0)
\until break;
\line }
\line }

| Result | Meaning | Next step |
|--------|---------|-----------|
| Bytes, with `VMNL_NET_SUCCESS` | Bytes arrived | Use them, then receive again |
| 0 bytes, with `VMNL_NET_SUCCESS` | The peer ended the stream | Stop receiving, as \ref getting_started_closing explains |
| 0 bytes, with `VMNL_NET_EAGAIN` | Nothing to read yet | Wait, then receive again |
| 0 bytes, with `VMNL_NET_ENOBUFS` or `VMNL_NET_ENOMEM` | The buffer is full, at the receive limit of the socket, or cannot grow | Consume bytes of the buffer, or free memory, then receive again |
| 0 bytes, with another code | The connection failed | Destroy the socket |

The buffer holds the bytes of every receive in order, so one view gives the whole line.
The client prints it, then clears the buffer for the next one.

\skip Printing the line
\until vmnl_net_buffer_clear

## Send back what comes

The server receives first, through connection, the socket that its listener accepted.
It does not know how many bytes come, so it receives until the end of the stream.

\dontinclude example_socket_stream_echo.c
\skip while (vmnl_net_socket_stream_wait_for(connection
\until vmnl_net_socket_stream_receive

After each receive, it sends the same buffer back with the loop of its client, then waits for the next bytes.

A peer can send more bytes than the program reads, so a receive into a buffer stops at the receive limit of the socket, and fails with `VMNL_NET_ENOBUFS` until the program consumes bytes.
vmnl_net_socket_stream_set_receive_limit() changes this limit.

The buffer serves the clients one after the other, so the bytes that a client did not take are cleared before the next one.

\skip The bytes this client did not take
\until vmnl_net_buffer_clear

## Send messages over a stream

A stream keeps no boundary between messages, so a program marks them, with a length before each one or a delimiter that vmnl_net_buffer_find() finds.
A struct sent as it is carries the padding and the byte order of its host.
A program writes its fields one by one instead, with a byte order that both peers know, like the most significant byte first.
The library plans a serialization for 0.4.0.

Previous: \ref getting_started_buffers \n
Next: \ref getting_started_timers
