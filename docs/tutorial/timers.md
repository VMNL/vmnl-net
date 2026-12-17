# Timers {#getting_started_timers}

> Last update: December 17, 2026

A timer calls a function of the program after a delay, once or at each interval.
A game sends its state at a fixed rate with one, and a server drops a client that stays silent.
The library has no thread of its own, so a timer only fires when the loop of the program asks for it.
This chapter follows \ref example_context_advance.c, which fires three heartbeats.

| Word | Meaning |
|------|---------|
| Callback | The function that the timer calls |
| Timeout | The time before the first call |
| Interval | The time between the next calls, 0 for a timer that fires once |
| Deadline | The time of the next call |

Every time is in nanoseconds.

## Write the callback

The callback gets its timer, how late it is called, and a pointer chosen by the program.
Here, the pointer gives the number of heartbeats, and the callback stops its timer after the third one.

\dontinclude example_context_advance.c
\skip static void count_heartbeats
\until }
\line }

## Create the timer

The timer takes the callback and its pointer, and does nothing until it starts.

\skip unsigned nheartbeats
\until vmnl_net_timer_create

## Start it

The interval makes the timer fire again, as a new timer fires once.
The start then gives the timer to the context, with its timeout.

\skip We want a first heartbeat
\until vmnl_net_timer_start

The timeout counts from the last call to vmnl_net_context_advance(), or from the creation of the context before the first call.
The heartbeats are then due 50, 150 and 250 ms after the creation of the context.

## Sleep until the next deadline

A loop that checks its timers without a pause keeps the processor busy, so it sleeps in the wait of its socket.
vmnl_net_context_remaining() gives the time left before the next deadline, which the program uses as the timeout of the wait.
The wait ends when bytes come, or fails with `VMNL_NET_ETIMEDOUT` once a timer is due.
Here, no client reaches the socket, netsock, so only the timer ends the wait.

\skip uint8_t bytes[512]
\until break;
\line }

## Fire the timers

After each wait, the program gives the current time to vmnl_net_context_advance(), which calls the callbacks of the timers that are due.

\until vmnl_net_context_advance
\line }

A timer fires a little after its deadline, or later when the loop was busy, but never before.
After several missed intervals, a periodic timer fires once, and its next deadlines stay the same.

## Choose when to fire them

| Program | Its loop |
|---------|----------|
| A game with frames | Receives from each socket until `VMNL_NET_EAGAIN`, sends, then calls vmnl_net_context_advance() once per frame |
| A server | Waits for the time that vmnl_net_context_remaining() gives at most, then calls vmnl_net_context_advance() |

Without an active timer, vmnl_net_context_remaining() gives `VMNL_NET_CLOCK_INF`, so the server sleeps until its socket is ready.

## Destroy the timer

A timer goes before its context, like a socket.

\skip return 1;
\skip vmnl_net_socket_datagram_destroy
\until vmnl_net_context_destroy

Previous: \ref getting_started_send_receive \n
Next: \ref getting_started_closing
