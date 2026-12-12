#include "socket_stream_benchmarks.hpp"

static void socket_stream_receive_views(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);
    std::vector<uint8_t> bytes(STREAM_SIZE);
    VmnlNetBufferView view = {};
    VmnlNetError error = VMNL_NET_SUCCESS;
    size_t nbytes;

    view.data = bytes.data();
    view.size = (VmnlNetBufferViewSize) state.range(0);
    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        state.PauseTiming();
        if (connections.send(state, connections.server(0), STREAM_BATCH * (size_t) view.size) == false) {
            break;
        }
        state.ResumeTiming();
        for (nbytes = 0; nbytes < STREAM_BATCH * (size_t) view.size;) {
            nbytes += vmnl_net_socket_stream_receive_views(connections.client(0), &view, 1, &error);
            if (error != VMNL_NET_SUCCESS && error != VMNL_NET_EAGAIN) {
                state.SkipWithError("vmnl_net_socket_stream_receive_views() failed");
                break;
            }
        }
    }
    state.counters["receive_views"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_stream_receive_views, tcp_ipv4, tcp_ipv4)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
BENCHMARK_CAPTURE(socket_stream_receive_views, tcp_ipv6, tcp_ipv6)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
