# Addresses {#getting_started_addresses}

> Last update: December 17, 2026

An address is the IP address of a host with a port.
A socket receives on its own address, which it gets when it binds, or from the system at its first send or connect.
It sends or connects to the address of its peer.
This chapter follows \ref example_address_basics.c.

## Make an address

An IPv4 address looks like 192.0.2.1, and an IPv6 address like 2001:db8::1.
vmnl_net_address_make() reads the text of an IP address, with a port from 0 to 65535.
It reads no host name, like localhost, as name resolution only comes in 0.6.0.

\dontinclude example_address_basics.c
\skip VmnlNetError error
\until }

## Print an address

vmnl_net_address_as_string() writes the IP address as text, which helps to log a peer.
The port is a field of the address, so the program prints it itself.

\skip AS_STRING_SIZE fits
\until printf

## Compare two addresses

vmnl_net_address_is_equal() tells whether two addresses are the same.
An IPv4 address and its form mapped into IPv6, like 192.0.2.1 and ::ffff:192.0.2.1, make equal addresses.

\skip VmnlNetAddress mapped
\until vmnl_net_address_is_equal

## Choose the IP address

127.0.0.1 and ::1 are the loopback addresses, which only the sockets of this host can reach.
They suit tests, for example.
The wildcard address, 0.0.0.0 in IPv4 and :: in IPv6, binds a socket to every network interface of the host, like Wi-Fi, Ethernet or the loopback, so other hosts reach it too.
`VMNL_NET_ADDRESS_ANY` holds the text ::.

| Usage | IPv4 | IPv6 |
|-------|------|------|
| Receive from the programs of this host only | 127.0.0.1 | ::1 |
| Receive from every host | 0.0.0.0 | `VMNL_NET_ADDRESS_ANY`, which takes IPv4 peers too |
| Send or connect to a server | The IP address of the server | The IP address of the server |

## Choose the port

An ephemeral port is a free port that the system picks for a socket, from a range of its own.

| Port | Usage |
|------|-------|
| `VMNL_NET_ADDRESS_ANY_PORT` | The system picks an ephemeral port, and the program reads it back after the bind |
| 1024 to 32767 | A fixed port for a server, which its clients know |
| Below 1024 | Privileged ports, which can need the rights of an administrator |

The programs of the next chapters make their addresses in the same way.

| Program | IP address | Port |
|---------|------------|------|
| \ref example_socket_stream_echo.c, a server | `VMNL_NET_ADDRESS_ANY`, so every host reaches it | 4242, which its clients know |
| \ref example_socket_stream_client.c, its client | The argument of the program, or 127.0.0.1 | 4242 |
| \ref example_socket_datagram_basics.c, both peers in one program | 127.0.0.1, as no other host needs it | `VMNL_NET_ADDRESS_ANY_PORT`, as the program reads the port back |

## Choose IPv4 or IPv6

A socket uses one IP version, which the program passes at its creation.
vmnl_net_address_version() reads it from an address.
An IPv6 socket also reaches IPv4 peers, and sees their address mapped into IPv6, like ::ffff:192.0.2.1.

| Program | Choice | Why |
|---------|--------|-----|
| A server that other machines reach | IPv6, with `VMNL_NET_ADDRESS_ANY` | One socket accepts both IPv4 and IPv6 clients |
| The same server on a host without IPv6 | IPv4, with 0.0.0.0 | The IPv6 socket fails there with `VMNL_NET_EAFNOSUPPORT` |
| A client | The version of the address of the server | vmnl_net_address_version() reads it, so the client never picks it |
| A program that stays on one machine | IPv4, with 127.0.0.1 | Every host has it, even without IPv6 |

The \ref Address page gives the fields of the struct and the other functions.

Previous: \ref getting_started_context \n
Next: \ref getting_started_sockets
