#include "socket_stream_benchmarks.hpp"

static void socket_stream_set_keep_alive(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);

    if (connections.create(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_set_keep_alive(connections.client(0), true, NULL));
    }
}

BENCHMARK(socket_stream_set_keep_alive);
