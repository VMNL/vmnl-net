#include "../../buffer/buffer_benchmarks.hpp"
#include "socket_stream_benchmarks.hpp"

static void socket_stream_receive(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);
    Buffers buffers(state, VMNL_NET_BUFFER_FLAT, (size_t) state.range(0), STREAM_BATCH);
    VmnlNetError error = VMNL_NET_SUCCESS;

    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        state.PauseTiming();
        buffers.clear();
        if (connections.send(state, connections.server(0), STREAM_BATCH * (size_t) state.range(0)) == false) {
            break;
        }
        state.ResumeTiming();
        for (size_t it = 0; it < STREAM_BATCH; it++) {
            while (vmnl_net_buffer_size(buffers[it]) < (size_t) state.range(0)) {
                vmnl_net_socket_stream_receive(connections.client(0), buffers[it], &error);
                if (error != VMNL_NET_SUCCESS && error != VMNL_NET_EAGAIN) {
                    state.SkipWithError("vmnl_net_socket_stream_receive() failed");
                    return;
                }
            }
        }
    }
    state.counters["receive"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_stream_receive, tcp_ipv4, tcp_ipv4)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
BENCHMARK_CAPTURE(socket_stream_receive, tcp_ipv6, tcp_ipv6)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
