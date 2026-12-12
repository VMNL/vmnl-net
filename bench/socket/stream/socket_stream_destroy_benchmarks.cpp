#include "socket_stream_benchmarks.hpp"

static void socket_stream_destroy(benchmark::State &state, const StreamType &type)
{
    Connections context(state, type);
    std::vector<VmnlNetSocketStream *> sockets(STREAM_BATCH);

    for (auto _ : state) {
        state.PauseTiming();
        for (size_t it = 0; it < sockets.size(); it++) {
            sockets[it] = vmnl_net_socket_stream_create(type.type, type.version, NULL);
        }
        state.ResumeTiming();
        for (const auto &netsock : sockets) {
            vmnl_net_socket_stream_destroy(netsock);
        }
    }
    state.counters["destroy"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_stream_destroy, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_stream_destroy, tcp_ipv6, tcp_ipv6);
