/**
 * \file socket_stream_benchmarks.hpp
 * \brief Types, sizes and connections shared by the stream and listener socket benchmarks.
 */

#ifndef VMNL_NET_SOCKET_STREAM_BENCHMARKS_HPP
#define VMNL_NET_SOCKET_STREAM_BENCHMARKS_HPP

#include <vmnl/net/context.h>
#include <vmnl/net/socket/listener.h>

#include <benchmark/benchmark.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#define STREAM_BATCH       64 /*!< Sockets that an iteration creates, connects, accepts, shuts down or destroys, or sends and receives that it makes. */
#define STREAM_SIZE        8192 /*!< Size of the largest send of the benchmarks. */
#define STREAM_BUFFER_SIZE 1048576 /*!< Size of the system's buffers of a socket, which hold a batch of the largest sends. */
#define STREAM_TIMEOUT     VMNL_NET_NANOSECONDS_PER_SECOND /*!< Time a helper waits at most for a connection, for room to send or for bytes. */

/**
 * \brief Types and IP version of the sockets of a benchmark, with the loopback address of the version.
 */
struct StreamType {
    VmnlNetSocketStreamType type; /*!< Type of the stream sockets. */
    VmnlNetSocketListenerType listener_type; /*!< Type of the listener, which accepts stream sockets of the same type. */
    VmnlNetAddressVersion version; /*!< IP version of the sockets. */
    const char *loopback; /*!< Loopback address of the version, as text. */
};

static const StreamType tcp_ipv4 = {VMNL_NET_SOCKET_STREAM_TCP, VMNL_NET_SOCKET_LISTENER_TCP, VMNL_NET_ADDRESS_IPV4, "127.0.0.1"}; /*!< TCP over IPv4. */
static const StreamType tcp_ipv6 = {VMNL_NET_SOCKET_STREAM_TCP, VMNL_NET_SOCKET_LISTENER_TCP, VMNL_NET_ADDRESS_IPV6, "::1"}; /*!< TCP over IPv6. */

/**
 * \brief Context, listener and connections of a benchmark, all of one type, destroyed with the object.
 *
 * The listener listens on the loopback address, on a port the system chooses.
 * A connection is a client socket connected to the listener, and a server socket that the listener accepted.
 * Every socket closes with a reset, so that no connection waits in TIME_WAIT and the ports stay free for the next iterations.
 */
class Connections {
  public:
    /**
     * \brief Creates the context and the listener.
     * \param state State of the benchmark, skipped with an error if a creation fails.
     * \param type Type of the sockets.
     */
    Connections(benchmark::State &state, const StreamType &type) : context(vmnl_net_context_create(NULL)), stream_type(type), bytes(STREAM_SIZE)
    {
        if (context == NULL) {
            state.SkipWithError("vmnl_net_context_create() failed");
            return;
        }
        listening = vmnl_net_socket_listener_create(type.listener_type, type.version, NULL);
        if (listening == NULL || vmnl_net_address_make(type.loopback, VMNL_NET_ADDRESS_ANY_PORT, &listening_address, NULL) == false || vmnl_net_socket_listener_listen(listening, &listening_address, NULL) == false || vmnl_net_socket_listener_local_address(listening, &listening_address, NULL) == false) {
            state.SkipWithError("vmnl_net_socket_listener_listen() failed");
        }
    }

    /**
     * \brief Closes the connections, then destroys the listener and the context.
     */
    ~Connections()
    {
        close();
        vmnl_net_socket_listener_destroy(listening);
        vmnl_net_context_destroy(context);
    }

    /**
     * \name Copies and moves
     * Not copyable nor movable, as two objects would destroy the sockets twice.
     * \{
     */
    Connections(const Connections &) = delete;
    Connections &operator=(const Connections &) = delete;
    Connections(Connections &&) = delete;
    Connections &operator=(Connections &&) = delete;
    /** \} */

    /**
     * \brief Creates client sockets, not connected yet, with their options set by set_options().
     * \param state State of the benchmark, skipped with an error if a creation or a setting fails.
     * \param nclients Number of clients to create.
     * \return true on success, false otherwise.
     */
    bool create(benchmark::State &state, size_t nclients)
    {
        for (size_t it = 0; it < nclients; it++) {
            VmnlNetSocketStream *netsock = vmnl_net_socket_stream_create(stream_type.type, stream_type.version, NULL);

            if (netsock == NULL) {
                state.SkipWithError("vmnl_net_socket_stream_create() failed");
                return false;
            }
            clients.push_back(netsock);
            if (set_options(state, netsock) == false) {
                return false;
            }
        }
        return true;
    }

    /**
     * \brief Starts the connection of each client to the listener.
     * \param state State of the benchmark, skipped with an error if a connection fails at once.
     * \return true on success, false otherwise.
     */
    bool start(benchmark::State &state)
    {
        for (const auto &netsock : clients) {
            if (vmnl_net_socket_stream_connect(netsock, &listening_address, NULL) == false) {
                state.SkipWithError("vmnl_net_socket_stream_connect() failed");
                return false;
            }
        }
        return true;
    }

    /**
     * \brief Waits for the connection of each client to complete, after start().
     * \param state State of the benchmark, skipped with an error if a connection fails or does not complete within #STREAM_TIMEOUT.
     * \return true on success, false otherwise.
     */
    bool complete(benchmark::State &state)
    {
        for (const auto &netsock : clients) {
            if (vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_STREAM_CONNECTED, STREAM_TIMEOUT, NULL) != VMNL_NET_SOCKET_STREAM_CONNECTED) {
                state.SkipWithError("vmnl_net_socket_stream_wait_for() failed");
                return false;
            }
        }
        return true;
    }

    /**
     * \brief Accepts a server socket for each client, with its options set by set_options().
     * \param state State of the benchmark, skipped with an error if an accept or a setting fails, or no connection waits within #STREAM_TIMEOUT.
     * \return true on success, false otherwise.
     * \remark The servers come in the order of the listener's queue, so server(0) is the peer of client(0) only with one connection.
     */
    bool accept(benchmark::State &state)
    {
        while (servers.size() < clients.size()) {
            VmnlNetSocketStream *netsock = NULL;

            if (vmnl_net_socket_listener_wait_for(listening, VMNL_NET_SOCKET_READABLE, STREAM_TIMEOUT, NULL) == VMNL_NET_SOCKET_READABLE) {
                netsock = vmnl_net_socket_listener_accept(listening, NULL, NULL);
            }
            if (netsock == NULL) {
                state.SkipWithError("vmnl_net_socket_listener_accept() failed");
                return false;
            }
            servers.push_back(netsock);
            if (set_options(state, netsock) == false) {
                return false;
            }
        }
        return true;
    }

    /**
     * \brief Creates clients, connects them and accepts their servers.
     * \param state State of the benchmark, skipped with an error if a step fails.
     * \param nconnections Number of connections to open.
     * \return true on success, false otherwise.
     */
    bool connect(benchmark::State &state, size_t nconnections)
    {
        return create(state, nconnections) == true && start(state) == true && complete(state) == true && accept(state) == true;
    }

    /**
     * \brief Sends bytes, waiting for room in the system's send buffer.
     * \param state State of the benchmark, skipped with an error if a send fails or no room comes within #STREAM_TIMEOUT.
     * \param netsock Connected socket to send on.
     * \param nbytes Number of unwritten bytes to send.
     * \return true on success, false otherwise.
     */
    bool send(benchmark::State &state, VmnlNetSocketStream *netsock, size_t nbytes)
    {
        VmnlNetBufferView view = {};
        VmnlNetError error = VMNL_NET_SUCCESS;

        view.data = bytes.data();
        while (nbytes > 0) {
            view.size = (VmnlNetBufferViewSize) std::min(nbytes, bytes.size());
            nbytes -= vmnl_net_socket_stream_send_views(netsock, &view, 1, &error);
            if (error == VMNL_NET_EAGAIN && vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_WRITABLE, STREAM_TIMEOUT, NULL) == VMNL_NET_SOCKET_WRITABLE) {
                continue;
            }
            if (error != VMNL_NET_SUCCESS) {
                state.SkipWithError("vmnl_net_socket_stream_send_views() failed");
                return false;
            }
        }
        return true;
    }

    /**
     * \brief Receives bytes, waiting for them.
     * \param state State of the benchmark, skipped with an error if a receive fails, the stream ends, or no byte comes within #STREAM_TIMEOUT.
     * \param netsock Connected socket to receive from.
     * \param nbytes Number of bytes to receive.
     * \return true on success, false otherwise.
     */
    bool receive(benchmark::State &state, VmnlNetSocketStream *netsock, size_t nbytes)
    {
        VmnlNetBufferView view = {};
        VmnlNetError error = VMNL_NET_SUCCESS;
        size_t nreceived;

        view.data = bytes.data();
        while (nbytes > 0) {
            view.size = (VmnlNetBufferViewSize) std::min(nbytes, bytes.size());
            if (vmnl_net_socket_stream_wait_for(netsock, VMNL_NET_SOCKET_READABLE, STREAM_TIMEOUT, NULL) != VMNL_NET_SOCKET_READABLE) {
                state.SkipWithError("vmnl_net_socket_stream_wait_for() failed");
                return false;
            }
            nreceived = vmnl_net_socket_stream_receive_views(netsock, &view, 1, &error);
            if (nreceived == 0 && error != VMNL_NET_EAGAIN) {
                state.SkipWithError("vmnl_net_socket_stream_receive_views() failed");
                return false;
            }
            nbytes -= nreceived;
        }
        return true;
    }

    /**
     * \brief Closes the connections with an abort, the clients not connected yet included.
     */
    void close()
    {
        for (const auto &netsock : servers) {
            vmnl_net_socket_stream_abort(netsock);
        }
        for (const auto &netsock : clients) {
            vmnl_net_socket_stream_abort(netsock);
        }
        servers.clear();
        clients.clear();
    }

    /**
     * \brief Gets the listener.
     * \return Listener of the connections.
     */
    VmnlNetSocketListener *listener() const
    {
        return listening;
    }

    /**
     * \brief Gets the address of the listener.
     * \return Address the listener listens on, with the port the system chose.
     */
    const VmnlNetAddress &address() const
    {
        return listening_address;
    }

    /**
     * \brief Gets a client socket.
     * \param index Index of the client, lower than the number created.
     * \return Client at \p index.
     */
    VmnlNetSocketStream *client(size_t index) const
    {
        return clients[index];
    }

    /**
     * \brief Gets a server socket.
     * \param index Index of the server, lower than the number accepted.
     * \return Server at \p index.
     */
    VmnlNetSocketStream *server(size_t index) const
    {
        return servers[index];
    }

  private:
    /**
     * \brief Sets the size of the system's buffers of a socket to #STREAM_BUFFER_SIZE.
     * \param state State of the benchmark, skipped with an error if a setting fails.
     * \param netsock Socket to set.
     * \return true on success, false otherwise.
     */
    static bool set_options(benchmark::State &state, VmnlNetSocketStream *netsock)
    {
        if (vmnl_net_socket_stream_set_receive_buffer_size(netsock, STREAM_BUFFER_SIZE, NULL) == false || vmnl_net_socket_stream_set_send_buffer_size(netsock, STREAM_BUFFER_SIZE, NULL) == false) {
            state.SkipWithError("vmnl_net_socket_stream_set_receive_buffer_size() failed");
            return false;
        }
        return true;
    }

    VmnlNetContext *context; /*!< Context that the sockets need. */
    StreamType stream_type; /*!< Type of the sockets. */
    std::vector<uint8_t> bytes; /*!< Bytes sent and received, never written nor read. */
    VmnlNetSocketListener *listening = NULL; /*!< Listener that the clients connect to. */
    VmnlNetAddress listening_address = {}; /*!< Address of the listener. */
    std::vector<VmnlNetSocketStream *> clients; /*!< Created clients. */
    std::vector<VmnlNetSocketStream *> servers; /*!< Accepted servers. */
};

#endif
