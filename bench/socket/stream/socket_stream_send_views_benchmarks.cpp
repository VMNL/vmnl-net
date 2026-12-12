#include "socket_stream_benchmarks.hpp"

static void socket_stream_send_views(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);
    std::vector<uint8_t> bytes(STREAM_SIZE);
    VmnlNetBufferView view = {};
    size_t nbytes = 0;

    view.data = bytes.data();
    view.size = (VmnlNetBufferViewSize) state.range(0);
    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        for (size_t it = 0; it < STREAM_BATCH; it++) {
            nbytes += vmnl_net_socket_stream_send_views(connections.client(0), &view, 1, NULL);
        }
        state.PauseTiming();
        if (nbytes != STREAM_BATCH * (size_t) view.size) {
            state.SkipWithError("vmnl_net_socket_stream_send_views() sent part of the bytes");
            break;
        }
        if (connections.receive(state, connections.server(0), nbytes) == false) {
            break;
        }
        nbytes = 0;
        state.ResumeTiming();
    }
    state.counters["send_views"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_stream_send_views, tcp_ipv4, tcp_ipv4)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
BENCHMARK_CAPTURE(socket_stream_send_views, tcp_ipv6, tcp_ipv6)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
