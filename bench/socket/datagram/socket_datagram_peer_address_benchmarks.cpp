#include "socket_datagram_benchmarks.hpp"

static void socket_datagram_peer_address(benchmark::State &state)
{
    Sockets sockets(state, udp_ipv4, 2);
    VmnlNetAddress address;

    if (sockets.bind(state) == false || vmnl_net_socket_datagram_connect(sockets[0], &sockets.address(1), NULL) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_datagram_peer_address(sockets[0], &address, NULL));
    }
}

BENCHMARK(socket_datagram_peer_address);
