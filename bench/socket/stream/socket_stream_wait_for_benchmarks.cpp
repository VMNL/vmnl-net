#include "socket_stream_benchmarks.hpp"

static void socket_stream_wait_for(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);

    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_wait_for(connections.client(0), VMNL_NET_SOCKET_WRITABLE, 0, NULL));
    }
}

BENCHMARK_CAPTURE(socket_stream_wait_for, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_stream_wait_for, tcp_ipv6, tcp_ipv6);

static void socket_stream_wait_for_connected(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);

    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_wait_for(connections.client(0), VMNL_NET_SOCKET_STREAM_CONNECTED, 0, NULL));
    }
}

BENCHMARK_CAPTURE(socket_stream_wait_for_connected, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_stream_wait_for_connected, tcp_ipv6, tcp_ipv6);
