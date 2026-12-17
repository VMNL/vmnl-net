# Getting Started {#getting_started}

> Last update: December 17, 2026

This guide is for developers who have already written C, but never used sockets.
It follows the life of a socket, from the context that comes before it to the destroy that ends it.
Each chapter cuts the examples of the library into blocks, explains each block, and links each function to the [API reference](https://vmnl.github.io/vmnl-net/topics.html).
The page of each example, linked at the start of each chapter, shows its whole program.
The chapters on TCP build an echo server and its client, which the last one runs.
[Beej's Guide to Network Programming](https://beej.us/guide/bgnet/) explains the system sockets behind this API in more depth.

## Words of the guide

| Word | Meaning |
|------|---------|
| Host | A machine on the network, with one IP address or more |
| Socket | An end of a communication, which the system opens for a program to send and receive through it |
| Peer | The socket at the other end |
| Port | A number that tells apart the sockets of a host, along with the IP address and the port of their peer |
| Bind | Give a socket its own IP address and port, so that peers reach it |

## The life of a socket

| Step | What happens | Chapter |
|------|--------------|---------|
| Create the context | The library gets ready, and starts Winsock, the sockets of Windows | \ref getting_started_context |
| Make an address | The program writes the IP address and the port of a socket or of its peer | \ref getting_started_addresses |
| Create the socket | The system opens a socket for UDP or TCP | \ref getting_started_sockets |
| Bind, listen or connect | The socket gets its own address, or reaches its peer | \ref getting_started_sockets |
| Wait | The program sleeps until a socket is ready | \ref getting_started_waiting |
| Fill a buffer | A buffer of the library holds the bytes to send and the bytes received | \ref getting_started_buffers |
| Send and receive | The bytes go out and come in without blocking | \ref getting_started_send_receive |
| Fire the timers | The timers call the functions of the program on time | \ref getting_started_timers |
| End the connection | A stream socket tells its peer that nothing else comes | \ref getting_started_closing |
| Destroy | The sockets and the timers go first, then the context | \ref getting_started_context, \ref getting_started_closing |

## Chapters

1. \subpage getting_started_context
2. \subpage getting_started_addresses
3. \subpage getting_started_sockets
4. \subpage getting_started_waiting
5. \subpage getting_started_buffers
6. \subpage getting_started_send_receive
7. \subpage getting_started_timers
8. \subpage getting_started_closing
9. \subpage getting_started_two_programs

## Run the examples

In a clone of the repository, build the examples without the tests.

```sh
cmake -B build -D VMNL_NET_BUILD_TESTS=OFF
cmake --build build
```

Then run one, like `./build/bin/vmnl_net_example_socket_stream_basics` on macOS and Linux, or `.\build\bin\Debug\vmnl_net_example_socket_stream_basics.exe` on Windows with Visual Studio.
Each one runs on its own, except the client, which needs a server running in another terminal.

| Example | What it does |
|---------|--------------|
| \ref example_socket_stream_basics.c | Runs a server and a client on the host itself, sends `hello`, shuts down the client, receives `hello` until the end of the stream, then destroys the sockets |
| \ref example_socket_stream_echo.c | Serves one client at a time on port 4242, and sends its bytes back through a buffer |
| \ref example_socket_stream_client.c | Connects to this server, at the IP address given as argument or 127.0.0.1, sends each line typed, and prints what comes back |
| \ref example_socket_datagram_basics.c | Sends a datagram over UDP, then receives it |
| \ref example_address_basics.c | Makes, prints and compares addresses |
| \ref example_buffer_basics.c | Writes into a buffer and reads from it |
| \ref example_context_advance.c | Fires a timer from the loop of the program |
| \ref example_allocator_set.c | Replaces the allocator of the library |

A program of your own installs the library and links to it, as the [README](https://github.com/VMNL/vmnl-net#installation) explains.

## After the guide

The API reference holds the contract of each function.
For a first program, read it in this order.

1. \ref Address, to make the addresses.
2. \ref Socket, for the calls that fail with `VMNL_NET_EAGAIN` and the waits.
3. \ref Buffer, to hold the bytes to send and the bytes received.
4. The family that the program needs, \ref SocketDatagram, or \ref SocketListener and \ref SocketStream.
5. \ref Error, for what to do after each code.
6. \ref Context, for the rules on threads, then \ref Timer.
