#include <vmnl/net/address.h>
#include <vmnl/net/buffer.h>
#include <vmnl/net/clock.h>
#include <vmnl/net/context.h>
#include <vmnl/net/error.h>
#include <vmnl/net/socket/datagram.h>
#include <vmnl/net/timer.h>

#include <stdio.h>

//! [callback]
static void count_heartbeats(VmnlNetTimer *timer, uint64_t lateness, void *data)
{
    unsigned *nheartbeats = data;

    (*nheartbeats)++;
    printf("Heartbeat %u, %llu ns late\n", *nheartbeats, (unsigned long long) lateness);
    // A callback can stop its own timer, here after the third heartbeat.
    if (*nheartbeats == 3) {
        vmnl_net_timer_stop(timer);
    }
}
//! [callback]

int main(void)
{
    VmnlNetError error;
    VmnlNetContext *context = vmnl_net_context_create(&error);

    if (context == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        return 1;
    }

    //! [start]
    unsigned nheartbeats = 0;

    // The callback gets nheartbeats at each expiration.
    VmnlNetTimer *timer = vmnl_net_timer_create(count_heartbeats, &nheartbeats, &error);

    if (timer == NULL) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_context_destroy(context);
        return 1;
    }

    // We want a first heartbeat in 50 ms, then one every 100 ms.
    vmnl_net_timer_set_interval(timer, VMNL_NET_NANOSECONDS_PER_SECOND / 10);
    vmnl_net_timer_start(context, timer, VMNL_NET_NANOSECONDS_PER_SECOND / 20);
    //! [start]

    // A server socket on a free port of the host itself, which no client reaches here.
    VmnlNetAddress address;

    if (vmnl_net_address_make("127.0.0.1", VMNL_NET_ADDRESS_ANY_PORT, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_timer_destroy(timer);
        vmnl_net_context_destroy(context);
        return 1;
    }

    VmnlNetSocketDatagram *netsock = vmnl_net_socket_datagram_create(VMNL_NET_SOCKET_DATAGRAM_UDP, vmnl_net_address_version(&address), &error);

    if (netsock == NULL || vmnl_net_socket_datagram_bind(netsock, &address, &error) == false) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_datagram_destroy(netsock);
        vmnl_net_timer_destroy(timer);
        vmnl_net_context_destroy(context);
        return 1;
    }

    //! [advance]
    uint8_t bytes[512];
    VmnlNetBufferView view = {.data = bytes, .size = sizeof bytes};

    // The loop sleeps in the wait of its socket, at most until the next deadline, then gives the time to the context, which calls the expired timers.
    // Here, it runs until the callback stops the timer, while no datagram comes.
    while (vmnl_net_timer_is_active(timer) == true) {
        uint64_t timeout = vmnl_net_context_remaining(context, vmnl_net_clock_now());

        if (vmnl_net_socket_datagram_wait_for(netsock, VMNL_NET_SOCKET_READABLE, timeout, &error) == VMNL_NET_SOCKET_READABLE) {
            // A server would handle the datagram here.
            vmnl_net_socket_datagram_receive_views(netsock, &view, 1, &error);
        } else if (error != VMNL_NET_ETIMEDOUT) {
            break;
        }
        vmnl_net_context_advance(context, vmnl_net_clock_now());
    }
    //! [advance]

    // The loop ends early only when the wait fails.
    if (vmnl_net_timer_is_active(timer) == true) {
        fprintf(stderr, "%s\n", vmnl_net_error_as_string(error));
        vmnl_net_socket_datagram_destroy(netsock);
        vmnl_net_timer_destroy(timer);
        vmnl_net_context_destroy(context);
        return 1;
    }
    vmnl_net_socket_datagram_destroy(netsock);
    vmnl_net_timer_destroy(timer);
    vmnl_net_context_destroy(context);
    return 0;
}
