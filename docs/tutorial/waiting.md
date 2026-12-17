# Waiting for sockets {#getting_started_waiting}

> Last update: December 17, 2026

No socket function blocks except the waits.
A call that would wait fails at once with `VMNL_NET_EAGAIN`, and the program waits for the socket before it calls again.
This chapter follows \ref example_socket_stream_client.c, which waits for its connection, and \ref example_socket_stream_echo.c, which waits for its clients.

## Choose what to wait for

Each family has its own wait, like vmnl_net_socket_stream_wait_for(), which sleeps until the socket is ready or until its timeout passes.
It returns the events that came, and writes its error code like every call.

| Event | The socket is ready when |
|-------|--------------------------|
| `VMNL_NET_SOCKET_READABLE` | A receive, or an accept on a listener, has something to give, like bytes, a connection, the end of a stream or an error |
| `VMNL_NET_SOCKET_WRITABLE` | Its send buffer, where the system keeps the bytes of the sends, has room, or a send has an error to give |
| `VMNL_NET_SOCKET_STREAM_CONNECTED` | The connection of a stream socket completed |

| Timeout | The wait |
|---------|----------|
| 0 | Checks the socket without sleeping |
| A number of nanoseconds, like `VMNL_NET_NANOSECONDS_PER_SECOND` | Sleeps for this time at most, rounded up to whole milliseconds, then fails with `VMNL_NET_ETIMEDOUT`, or `VMNL_NET_EAGAIN` for the wait of a connection |
| `VMNL_NET_CLOCK_INF` | Sleeps until the socket is ready |

## Wait for a connection to complete

The connect of the client started its connection, and a wait for `VMNL_NET_SOCKET_STREAM_CONNECTED` gives its result.
The connect requires this wait, as the library marks the socket connected during it, and a shutdown fails until then.

\dontinclude example_socket_stream_client.c
\skip Without a time limit, the wait gives
\until return 1;
\line }

Without a time limit, the wait for a server host that does not answer ends when the system gives up, after about 127 seconds on Linux, 75 on macOS and 21 on Windows.
A refusal ends it sooner.
A client that needs a shorter limit passes its own timeout.

| Result | Meaning | Next step |
|--------|---------|-----------|
| `VMNL_NET_SOCKET_STREAM_CONNECTED` | The connection completed | Send and receive |
| 0, with `VMNL_NET_EAGAIN` | The timeout passed while the connection was in progress | Wait again, or give up |
| 0, with another code, like `VMNL_NET_ECONNREFUSED` or `VMNL_NET_ETIMEDOUT` | The connection failed | Destroy the socket, and connect a new one |

## Accept a connection

The system of the server sets up the connection, and keeps it in a queue until the server accepts it, so a client can complete its connection before the accept.
The listener becomes readable once a connection waits, and the accept gives a stream socket for this client, named connection here.

\dontinclude example_socket_stream_echo.c
\skip The server serves one client
\until continue;
\line }

The accepted socket shares the port of the listener, as the system tells the connections apart by the addresses and the ports of their two ends.
The loop serves this client until its stream ends, then waits for the next one.

## Wait for several sockets

A wait covers one socket.
Waiting for several sockets at once comes with 0.6.0, and this section will then show a server with several clients.
Until then, a program passes the handles of its sockets to poll() on macOS and Linux, or WSAPoll() on Windows, as the \ref Socket page explains.

## Keep the loop running

The library has no thread of its own, so it only runs inside the calls of the program, as a [design decision of the library](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0007-no-background-thread.md) explains.
The system still sends and receives the bytes of the sockets between these calls.
A program whose loop computes for long runs the network in a thread of its own, with the rules of \ref getting_started_context on threads.

Previous: \ref getting_started_sockets \n
Next: \ref getting_started_buffers
