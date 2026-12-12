#include "../stream/socket_stream_benchmarks.hpp"

static void socket_listener_wait_for(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);

    if (connections.create(state, 1) == false || connections.start(state) == false || connections.complete(state) == false) {
        return;
    }
    if (vmnl_net_socket_listener_wait_for(connections.listener(), VMNL_NET_SOCKET_READABLE, STREAM_TIMEOUT, NULL) != VMNL_NET_SOCKET_READABLE) {
        state.SkipWithError("vmnl_net_socket_listener_wait_for() failed");
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_listener_wait_for(connections.listener(), VMNL_NET_SOCKET_READABLE, 0, NULL));
    }
}

BENCHMARK_CAPTURE(socket_listener_wait_for, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_listener_wait_for, tcp_ipv6, tcp_ipv6);
