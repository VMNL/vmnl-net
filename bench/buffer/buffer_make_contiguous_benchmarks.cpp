#include "buffer_benchmarks.hpp"

static void buffer_make_contiguous(benchmark::State &state, VmnlNetBufferType type)
{
    size_t nbytes = (size_t) state.range(0);
    Buffers buffers(state, type, BUFFER_CAPACITY, BUFFER_BATCH);
    VmnlNetBufferView view;

    for (auto _ : state) {
        state.PauseTiming();
        buffers.clear();
        if (buffers.commit(state, BUFFER_CAPACITY - 1) == false) {
            break;
        }
        for (size_t it = 0; it < buffers.size(); it++) {
            vmnl_net_buffer_consume(buffers[it], BUFFER_CAPACITY - 2, NULL);
        }
        if (buffers.commit(state, nbytes - 1) == false) {
            break;
        }
        state.ResumeTiming();
        for (size_t it = 0; it < buffers.size(); it++) {
            benchmark::DoNotOptimize(vmnl_net_buffer_make_contiguous(buffers[it], nbytes, &view, NULL));
        }
    }
    state.counters["make_contiguous"] = benchmark::Counter(BUFFER_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(buffer_make_contiguous, flat, VMNL_NET_BUFFER_FLAT)->ArgName("bytes")->RangeMultiplier(16)->Range(64, 16384);
BENCHMARK_CAPTURE(buffer_make_contiguous, ring, VMNL_NET_BUFFER_RING)->ArgName("bytes")->RangeMultiplier(16)->Range(64, 16384);
BENCHMARK_CAPTURE(buffer_make_contiguous, dynamic, VMNL_NET_BUFFER_DYNAMIC)->ArgName("bytes")->RangeMultiplier(16)->Range(64, 16384);
BENCHMARK_CAPTURE(buffer_make_contiguous, chunked, VMNL_NET_BUFFER_CHUNKED)->ArgName("bytes")->RangeMultiplier(16)->Range(64, 16384);
