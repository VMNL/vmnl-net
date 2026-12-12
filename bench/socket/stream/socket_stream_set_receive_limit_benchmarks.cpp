#include "socket_stream_benchmarks.hpp"

static void socket_stream_set_receive_limit(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);

    if (connections.create(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_set_receive_limit(connections.client(0), VMNL_NET_SOCKET_RECEIVE_LIMIT, NULL));
    }
}

BENCHMARK(socket_stream_set_receive_limit);
