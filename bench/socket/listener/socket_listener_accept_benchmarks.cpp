#include "../stream/socket_stream_benchmarks.hpp"

static void socket_listener_accept(benchmark::State &state, const StreamType &type)
{
    Connections connections(state, type);
    std::vector<VmnlNetSocketStream *> sockets(STREAM_BATCH);
    VmnlNetError error = VMNL_NET_SUCCESS;
    bool accepted;

    for (auto _ : state) {
        state.PauseTiming();
        if (connections.create(state, STREAM_BATCH) == false || connections.start(state) == false || connections.complete(state) == false) {
            break;
        }
        state.ResumeTiming();
        for (size_t it = 0; it < sockets.size(); it++) {
            do {
                sockets[it] = vmnl_net_socket_listener_accept(connections.listener(), NULL, &error);
            } while (sockets[it] == NULL && error == VMNL_NET_EAGAIN);
        }
        state.PauseTiming();
        accepted = true;
        for (const auto &netsock : sockets) {
            if (netsock == NULL) {
                accepted = false;
            }
            vmnl_net_socket_stream_abort(netsock);
        }
        connections.close();
        if (accepted == false) {
            state.SkipWithError("vmnl_net_socket_listener_accept() failed");
            break;
        }
        state.ResumeTiming();
    }
    state.counters["accept"] = benchmark::Counter(STREAM_BATCH, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
}

BENCHMARK_CAPTURE(socket_listener_accept, tcp_ipv4, tcp_ipv4);
BENCHMARK_CAPTURE(socket_listener_accept, tcp_ipv6, tcp_ipv6);
