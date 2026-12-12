#include "../stream/socket_stream_benchmarks.hpp"

static void socket_listener_listen(benchmark::State &state, const StreamType &type)
{
    Connections context(state, type);
    std::vector<VmnlNetSocketListener *> sockets(STREAM_BATCH);
    VmnlNetAddress address;

    if (vmnl_net_address_make(type.loopback, VMNL_NET_ADDRESS_ANY_PORT, &address, NULL) == false) {
        state.SkipWithError("vmnl_net_address_make() failed");
    }
    for (auto _ : state) {
        state.PauseTiming();
        for (size_t it = 0; it < sockets.size(); it++) {
            sockets[it] = vmnl_net_socket_listener_create(type.listener_type, type.version, NULL);
        }
        state.ResumeTiming();
        for (const auto &netsock : sockets) {
            vmnl_net_socket_listener_listen(netsock, &address, NULL);
        }
        state.PauseTiming();
        for (const auto &netsock : sockets) {
            vmnl_net_socket_listener_destroy(netsock);
        }
        state.ResumeTiming();
    }
    state.counters["listen"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_listener_listen, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_listener_listen, tcp_ipv6, tcp_ipv6);
