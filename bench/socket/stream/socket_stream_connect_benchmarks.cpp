#include "socket_stream_benchmarks.hpp"

static void socket_stream_connect(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);

    for (auto _ : state) {
        state.PauseTiming();
        if (connections.create(state, STREAM_BATCH) == false) {
            break;
        }
        state.ResumeTiming();
        for (size_t it = 0; it < STREAM_BATCH; it++) {
            vmnl_net_socket_stream_connect(connections.client(it), &connections.address(), NULL);
        }
        state.PauseTiming();
        if (connections.complete(state) == false || connections.accept(state) == false) {
            break;
        }
        connections.close();
        state.ResumeTiming();
    }
    state.counters["connect"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_stream_connect, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_stream_connect, tcp_ipv6, tcp_ipv6);
