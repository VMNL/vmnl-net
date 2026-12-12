#include "socket_stream_benchmarks.hpp"

static void socket_stream_local_address(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);
    VmnlNetAddress address;

    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_local_address(connections.client(0), &address, NULL));
    }
}

BENCHMARK(socket_stream_local_address);
