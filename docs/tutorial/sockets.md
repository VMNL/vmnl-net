# Creating a socket {#getting_started_sockets}

> Last update: December 17, 2026

This chapter creates the three families of sockets.
It follows \ref example_socket_datagram_basics.c for UDP, and an echo server with its client, \ref example_socket_stream_echo.c and \ref example_socket_stream_client.c, for TCP.
Each program first makes its address, as \ref getting_started_addresses shows.

## Choose a family

| Socket | Protocol | Delivery | Usage |
|--------|----------|----------|-------|
| Datagram socket | UDP | Separate messages, each one whole, which can arrive out of order, twice or never | Data that is useless once late, like the state of a game, as the next message replaces a lost one |
| Stream socket | TCP | Bytes in order and without loss while the connection with one peer lasts | Data that must all arrive, like a chat or a file |
| Listener socket | TCP | No bytes, as it accepts each connection of a client as a stream socket | A TCP server |

TCP delivers the bytes in order, so after a lost packet, the system of the receiver holds the bytes that came next until the lost one is sent again.
A game wants the newest state at once, and a late one is useless, so it sends its states over UDP.

## Choose the sockets of a server and a client

| Role | Over UDP | Over TCP |
|------|----------|----------|
| Server | A datagram socket, bound to a port that the clients know | A listener, then a stream socket per client from its accept |
| Client | A datagram socket, which needs no bind | A stream socket, which connects to the server |

## Create a UDP socket

The type picks the transport, and the address picks the IP version.
A create that fails returns NULL.

\dontinclude example_socket_datagram_basics.c
\skip The type picks UDP
\until return 1;
\line }

Binding gives the socket its address, so a peer can send to it.

\skip Binding gives
\until return 1;
\line }

The receiver took `VMNL_NET_ADDRESS_ANY_PORT`, so it reads back the port that the system picked.

\skip We then retrieve
\until return 1;
\line }

A socket that only sends needs no bind.

\skip An unbound socket
\until VmnlNetSocketDatagram *sender

## Create a TCP server

A server creates a listener, which listens on an address.
Listening binds the listener, then lets the system set up the connections of the clients.

\dontinclude example_socket_stream_echo.c
\skip VmnlNetSocketListener *listener
\until return 1;
\line }

## Create a TCP client

A client creates a stream socket, then connects it to the address of the server.
The connect only starts the connection, which completes later, as \ref getting_started_waiting shows.

\dontinclude example_socket_stream_client.c
\skip VmnlNetSocketStream *client
\until return 1;
\line }

The pages of the families, \ref SocketDatagram, \ref SocketStream and \ref SocketListener, give the reference of these functions and the differences between systems.

Previous: \ref getting_started_addresses \n
Next: \ref getting_started_waiting
