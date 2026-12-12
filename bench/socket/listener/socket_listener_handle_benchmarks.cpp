#include "../stream/socket_stream_benchmarks.hpp"

static void socket_listener_handle(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);

    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_listener_handle(connections.listener()));
    }
}

BENCHMARK(socket_listener_handle);
