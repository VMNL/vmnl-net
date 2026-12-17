# Two programs {#getting_started_two_programs}

> Last update: December 17, 2026

The echo server and its client, \ref example_socket_stream_echo.c and \ref example_socket_stream_client.c, are two programs that agree on port 4242.
This chapter runs them, on one machine then on two.

## Follow an exchange

| Server | Client | Chapter |
|--------|--------|---------|
| Listens on port 4242 | | \ref getting_started_sockets |
| Waits for a connection | Connects, then waits for the result | \ref getting_started_waiting |
| Accepts the connection | Reads a line typed, and writes it into its buffer | \ref getting_started_waiting, \ref getting_started_buffers |
| Receives the line | Sends the line | \ref getting_started_send_receive |
| Sends the line back | Receives until the whole line came, then prints it | \ref getting_started_send_receive |
| Receives the end of the stream | Destroys its socket once the input ends | \ref getting_started_closing |
| Destroys the connection, then waits for the next client | Destroys its context, then exits | \ref getting_started_closing |

## Run them

Start the server in one terminal, then the client in another one, and type a line.
The end of the input, Ctrl+D on macOS and Linux, or Ctrl+Z then Enter on Windows, ends the client.

```sh
./build/bin/vmnl_net_example_socket_stream_echo
./build/bin/vmnl_net_example_socket_stream_client
```

On Windows with Visual Studio, the programs are `.\build\bin\Debug\vmnl_net_example_socket_stream_echo.exe` and `.\build\bin\Debug\vmnl_net_example_socket_stream_client.exe`.

## Run them on two machines

The client then takes the IP address of the server as its argument.
`ipconfig` shows it on Windows, `ip address` on Linux and `ifconfig` on macOS.
An IPv6 address that starts with fe80:: needs a zone, like \%en0, which vmnl_net_address_make() refuses.
The client takes the IPv4 address of the server instead, or another IPv6 address.

```sh
./build/bin/vmnl_net_example_socket_stream_client 192.168.1.20
```

Here, 192.168.1.20 stands for the IP address of the server.
Both machines are on the same local network.
The firewall of the server may ask to let the program receive.
A home router shares one public IPv4 address between the hosts of its network, so a host behind it is not reachable from outside, unless the router forwards the port to it.
With IPv6, the firewall of the router usually blocks it in the same way.

Previous: \ref getting_started_closing \n
Back to \ref getting_started "Getting Started"
