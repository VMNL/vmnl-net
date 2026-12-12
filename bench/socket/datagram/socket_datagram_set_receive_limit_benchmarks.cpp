#include "socket_datagram_benchmarks.hpp"

static void socket_datagram_set_receive_limit(benchmark::State &state)
{
    Sockets sockets(state, udp_ipv4, 1);

    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_datagram_set_receive_limit(sockets[0], VMNL_NET_SOCKET_RECEIVE_LIMIT, NULL));
    }
}

BENCHMARK(socket_datagram_set_receive_limit);
