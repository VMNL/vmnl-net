#include "../stream/socket_stream_benchmarks.hpp"

static void socket_listener_local_address(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);
    VmnlNetAddress address;

    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_listener_local_address(connections.listener(), &address, NULL));
    }
}

BENCHMARK(socket_listener_local_address);
