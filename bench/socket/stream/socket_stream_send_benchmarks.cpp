#include "../../buffer/buffer_benchmarks.hpp"
#include "socket_stream_benchmarks.hpp"

static void socket_stream_send(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);
    Buffers buffers(state, VMNL_NET_BUFFER_FLAT, STREAM_SIZE, STREAM_BATCH);
    size_t nbytes = 0;

    if (connections.connect(state, 1) == false) {
        return;
    }
    for (auto _ : state) {
        state.PauseTiming();
        if (buffers.commit(state, (size_t) state.range(0)) == false) {
            break;
        }
        state.ResumeTiming();
        for (size_t it = 0; it < STREAM_BATCH; it++) {
            nbytes += vmnl_net_socket_stream_send(connections.client(0), buffers[it], NULL);
        }
        state.PauseTiming();
        if (nbytes != STREAM_BATCH * (size_t) state.range(0)) {
            state.SkipWithError("vmnl_net_socket_stream_send() sent part of the bytes");
            break;
        }
        if (connections.receive(state, connections.server(0), nbytes) == false) {
            break;
        }
        nbytes = 0;
        state.ResumeTiming();
    }
    state.counters["send"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_stream_send, tcp_ipv4, tcp_ipv4)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
BENCHMARK_CAPTURE(socket_stream_send, tcp_ipv6, tcp_ipv6)->ArgName("bytes")->RangeMultiplier(8)->Range(64, STREAM_SIZE);
