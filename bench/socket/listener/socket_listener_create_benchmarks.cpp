#include "../stream/socket_stream_benchmarks.hpp"

static void socket_listener_create(benchmark::State &state, const StreamType &type)
{
    Connections context(state, type);
    std::vector<VmnlNetSocketListener *> sockets(STREAM_BATCH);
    bool created;

    for (auto _ : state) {
        for (size_t it = 0; it < sockets.size(); it++) {
            sockets[it] = vmnl_net_socket_listener_create(type.listener_type, type.version, NULL);
        }
        state.PauseTiming();
        created = true;
        for (const auto &netsock : sockets) {
            if (netsock == NULL) {
                created = false;
            }
            vmnl_net_socket_listener_destroy(netsock);
        }
        if (created == false) {
            state.SkipWithError("vmnl_net_socket_listener_create() failed");
            break;
        }
        state.ResumeTiming();
    }
    state.counters["create"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_listener_create, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_listener_create, tcp_ipv6, tcp_ipv6);
