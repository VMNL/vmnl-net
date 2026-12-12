#include "buffer_benchmarks.hpp"

#include <cstring>

static void buffer_find(benchmark::State &state, VmnlNetBufferType type)
{
    Buffers buffers(state, type, BUFFER_CAPACITY, 1);
    std::vector<VmnlNetBufferView> views(BUFFER_VIEWS);
    size_t nviews = views.size();

    if (buffers.commit(state, (size_t) state.range(0)) == false) {
        return;
    }
    (void) vmnl_net_buffer_data(buffers[0], 0, views.data(), &nviews);
    for (size_t it = 0; it < nviews; it++) {
        std::memset(views[it].data, 0, views[it].size);
    }
    for (auto _ : state) {
        size_t position = 0;

        benchmark::DoNotOptimize(vmnl_net_buffer_find(buffers[0], "\r\n", 0, 2, &position));
    }
}

BENCHMARK_CAPTURE(buffer_find, flat, VMNL_NET_BUFFER_FLAT)->ArgName("bytes")->RangeMultiplier(16)->Range(64, BUFFER_CAPACITY);
BENCHMARK_CAPTURE(buffer_find, ring, VMNL_NET_BUFFER_RING)->ArgName("bytes")->RangeMultiplier(16)->Range(64, BUFFER_CAPACITY);
BENCHMARK_CAPTURE(buffer_find, dynamic, VMNL_NET_BUFFER_DYNAMIC)->ArgName("bytes")->RangeMultiplier(16)->Range(64, BUFFER_CAPACITY);
BENCHMARK_CAPTURE(buffer_find, chunked, VMNL_NET_BUFFER_CHUNKED)->ArgName("bytes")->RangeMultiplier(16)->Range(64, BUFFER_CAPACITY);
