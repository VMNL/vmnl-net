# Buffers {#getting_started_buffers}

> Last update: December 17, 2026

A buffer of the library, `VmnlNetBuffer`, holds the bytes of a program between calls, like the bytes to send or the bytes received, and some types grow when they are full.
It is not the send or the receive buffer of the system, which holds the bytes of a socket inside the system.
The program reaches the memory of a buffer through a view, `VmnlNetBufferView`, which points to bytes with `.data` and `.size`.
This chapter follows \ref example_buffer_basics.c.

## Choose a type

| Need | Type |
|------|------|
| Packets of a known maximum size | `VMNL_NET_BUFFER_FLAT` |
| Messages of unknown size, and most uses | `VMNL_NET_BUFFER_DYNAMIC` |
| A stream in a fixed memory | `VMNL_NET_BUFFER_RING` |
| Large transfers, like files | `VMNL_NET_BUFFER_CHUNKED` |

The \ref Buffer page compares the four types in detail.

## Create a buffer

\dontinclude example_buffer_basics.c
\skip We already know the size
\until return 1;
\line }

## Write into it

Writing takes two steps.
vmnl_net_buffer_prepare() gives views of the free space, where the program writes, here with memcpy().
The bytes go straight into the buffer, without an intermediate copy.
Its nviews gives the number of views of the array on input, and the number of views filled on output, one for a flat buffer.

\skip const char payload[]
\until return 1;
\line }

vmnl_net_buffer_commit() then makes the written bytes readable.
A receive into a buffer does both steps itself.

\skip Writing to the buffer through
\until return 1;
\line }

## Read from it

vmnl_net_buffer_data() gives a view of the stored bytes, and vmnl_net_buffer_consume() drops the bytes handled.
A send from a buffer does both steps itself.

\skip vmnl_net_buffer_prepare() may have updated
\until return 1;
\line }

The destroy frees the memory of the buffer.

\skip Once done
\until vmnl_net_buffer_destroy

Previous: \ref getting_started_waiting \n
Next: \ref getting_started_send_receive
