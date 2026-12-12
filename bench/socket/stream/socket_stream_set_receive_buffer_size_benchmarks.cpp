#include "socket_stream_benchmarks.hpp"

static void socket_stream_set_receive_buffer_size(benchmark::State &state)
{
    Connections connections(state, tcp_ipv4);

    if (connections.create(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        benchmark::DoNotOptimize(vmnl_net_socket_stream_set_receive_buffer_size(connections.client(0), STREAM_BUFFER_SIZE, NULL));
    }
}

BENCHMARK(socket_stream_set_receive_buffer_size);
