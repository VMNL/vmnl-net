#include "socket_stream_benchmarks.hpp"

static void socket_stream_handle(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);

    if (connections.create(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_handle(connections.client(0)));
    }
}

BENCHMARK(socket_stream_handle);
