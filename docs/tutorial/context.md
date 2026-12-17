# The context {#getting_started_context}

> Last update: December 17, 2026

The context is the center of the library.
A program creates it before its sockets and timers, and destroys it after them.
This chapter follows the start and the end of \ref example_socket_datagram_basics.c.

## Include the headers

Each module has its own header, so a program includes the header of each module it uses.

\dontinclude example_socket_datagram_basics.c
\skip #include
\until <stdio.h>

## Create the context

On Windows, the context starts Winsock, the sockets of the system.
It also holds the timers, and fires them when the program calls vmnl_net_context_advance().
One context is enough for all the sockets of a program.
No socket function takes it, but it must stay alive while a socket is open.

\skip VmnlNetError error
\until VmnlNetContext *context

## Check the error

A call that can fail reports it through its return value, here NULL, and writes the reason into its last argument.
The code is written on every call, `VMNL_NET_SUCCESS` included, so it only describes the last call.
vmnl_net_error_as_string() turns it into text.

\skip if (context == NULL)
\until }

The last argument can be NULL when the program does not need the reason.
The \ref Error page gives the cause of each code, and what to do next.

## Use one thread at a time

The library has no lock, so a context, like each socket, is used by one thread at a time.
A program with several threads gives each one its own objects, as the \ref Context page explains.

## Destroy it last

A socket needs its context while it is open, so the sockets go first, then the context.
The receiver and the sender of this example come in the next chapters.

\skip The sockets go before
\until vmnl_net_context_destroy

A destroy accepts NULL and does nothing, so the cleanup after a failed create needs no check.

Previous: \ref getting_started "Getting Started" \n
Next: \ref getting_started_addresses
