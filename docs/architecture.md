# Architecture

vmnl-net is a C11 library linked into the application, statically or as a shared library.
It runs no service and no thread of its own. Every function runs inside an application call, on the thread that owns the context.

## Layers

The library is built in layers, each module pointing to the ones it uses.
In the diagram, solid lines show what exists and dotted ones what is planned, following the [roadmap](../README.md#roadmap).

Every module reports its failures with errors, so those arrows are left out.
RUDP is a connection over UDP with reliable and unreliable channels.
Text chat uses the reliable ones, voice chat the unreliable ones, without retransmission.

```mermaid
%%{init: {"theme": "neutral"}}%%
block-beta
    columns 1

    block:SERVICES
        columns 10
        SERVICES_TITLE["Services"]
        HTTP["<sup>0.8</sup> HTTP(S) client"]
        space:5
        CHAT["<sup>0.9</sup> text chat"]
        VOICE["<sup>0.9</sup> voice chat"]
        space
    end

    block:PROTOCOLS
        columns 10
        PROTOCOLS_TITLE["Protocols"]
        TCP["<sup>0.3</sup> TCP"]
        space:2
        CRYPT["<sup>0.10</sup> encryption"]
        space
        UDP["<sup>0.3</sup> UDP"]
        RUDP["<sup>0.5</sup> RUDP"]
        FRAG["<sup>0.7</sup> fragmentation"]
        space
    end

    block:IO
        columns 10
        IO_TITLE["I/O"]
        SOCKET["<sup>0.3</sup> system sockets"]
        space:4
        POLL["<sup>0.6</sup> polling"]
        space
        DNS["<sup>0.6</sup> DNS resolution"]
        space
    end

    block:DATA
        columns 10
        DATA_TITLE["Data"]
        BUFFER["<sup>0.2</sup> buffer API"]
        space:3
        SER["<sup>0.4</sup> serialization"]
        space:2
        ADDRESS["<sup>0.3</sup> addresses"]
        space
    end

    block:BUFFERS
        columns 10
        BUFFERS_TITLE["Buffers"]
        FLAT["<sup>0.3</sup> flat"]
        RING["<sup>0.2</sup> ring"]
        DYNAMIC["<sup>0.2</sup> dynamic"]
        CHUNKED["<sup>0.3</sup> chunked"]
        space:5
    end

    block:TIME
        columns 10
        TIME_TITLE["Time"]
        space:6
        TIMER["<sup>0.2</sup> timers"]
        CLOCK["<sup>0.2</sup> clock"]
        space
    end

    block:CORE
        columns 10
        CORE_TITLE["Core"]
        space
        ALLOCATOR["<sup>0.1</sup> allocator"]
        space:3
        CONTEXT["<sup>0.1</sup> context"]
        ERROR["<sup>0.1</sup> errors"]
        VERSION["<sup>0.1</sup> version"]
        space
    end

    block:INTERNAL
        columns 10
        INTERNAL_TITLE["Internal"]
        space:4
        LIST["<sup>0.2</sup> intrusive list"]
        space:4
    end

    HTTP -.-> TCP
    CHAT -.-> RUDP
    VOICE -.-> RUDP
    RUDP -.-> UDP
    RUDP -.-> FRAG
    RUDP -.-> TIMER
    TCP --> SOCKET
    UDP --> SOCKET
    SOCKET -.-> POLL
    SOCKET --> BUFFER
    SOCKET --> ADDRESS
    SER -.-> BUFFER
    BUFFER --> FLAT
    BUFFER --> DYNAMIC
    BUFFER --> RING
    BUFFER --> CHUNKED
    POLL -.-> CONTEXT
    TIMER --> CONTEXT
    TIMER --> ALLOCATOR
    TIMER --> LIST
    CONTEXT --> TIMER
    CONTEXT --> CLOCK
    CONTEXT --> ALLOCATOR
    CONTEXT --> LIST
    FLAT --> ALLOCATOR
    DYNAMIC --> ALLOCATOR
    RING --> ALLOCATOR
    CHUNKED --> ALLOCATOR
    CHUNKED --> LIST

    classDef default stroke:#6f7e8e
    classDef title fill:none,stroke:none
    classDef planned stroke:#6f7e8e,stroke-dasharray: 4 3

    class SERVICES_TITLE,PROTOCOLS_TITLE,IO_TITLE,DATA_TITLE,BUFFERS_TITLE,TIME_TITLE,CORE_TITLE,INTERNAL_TITLE title
    class HTTP,CHAT,VOICE,RUDP,FRAG,CRYPT,POLL,DNS,SER planned
```

The application gives the time to its context, so the timers never read the clock themselves.
The bytes never go through a library copy on their way in or out. The application writes into the free space a buffer exposes and reads the stored bytes in place.

## Modules

### allocator

> 0.1

- Uses: the C runtime

One global allocator, replaceable by the application, with `malloc`, `realloc` and `free` by default.

### errors

> 0.1

The error codes every function reports, and their messages.

### version

> 0.1

The version of the library linked at run time.

### context

> 0.1

- Uses: allocator, clock, timers, list, Winsock2 on Windows

The state of one thread, with its active timers and the time given to its last advance.

### clock

> 0.2

- Uses: `clock_gettime()` on POSIX, `QueryPerformanceCounter()` on Windows

A monotonic clock in nanoseconds.

### list

> 0.2

An internal generic intrusive doubly linked list.

### timers

> 0.2, reworked in 0.3

- Uses: context, allocator, list

One-shot and periodic timers, fired by the time the application gives to its context.

### buffers

> 0.2 and 0.3

- Uses: allocator, list

Byte queues written and read in place, as flat, ring, dynamic or chunked buffers behind one API.

### addresses

> 0.3

- Uses: `inet_pton()` and `inet_ntop()`

IP addresses with a port, IPv4 and IPv6 alike, as a plain struct copied by value.
An IPv4 address is stored mapped into IPv6, so both share one type.

### system sockets

> 0.3

- Uses: buffers, addresses, the BSD sockets on POSIX and Winsock2 on Windows

An internal wrapper that merges the BSD sockets and Winsock2 into one set of functions.
A socket is non-blocking, not inherited by child processes except for a short window after the open and the accept on macOS, and never raises `SIGPIPE`, and an IPv6 socket also reaches IPv4 peers.
Where the systems differ, the wrapper gives one behavior only when an application meets the difference in normal use and the difference changes what it does, as [decision 0024](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0024-behaviours-across-systems.md) sets. The headers document the other differences per system.

### datagram sockets

> 0.3

- Uses: system sockets, buffers, addresses

Sockets that send and receive whole datagrams, one per call, through buffers or views.
UDP is their first type, and the options a type lacks fail with `VMNL_NET_ENOTSUP`.
A socket waits for the events of `socket.h` with a timeout, and a signal never ends the wait early.

### stream sockets

> 0.3

- Uses: system sockets, buffers, addresses

Sockets that send and receive a byte stream through buffers or views, over a connection that a connect starts and a wait completes.
TCP is their first type. A destruction ends the stream after the unsent bytes, or may reset it while received bytes are still unread, and an abort drops them and resets the connection.

### listener sockets

> 0.3

- Uses: system sockets, stream sockets, addresses

Sockets that listen on a local address and accept the connections as stream sockets of the matching type, TCP first.

## Dependencies

The library has no third-party dependency. It only needs the C runtime and the system sockets, Winsock2 on Windows and BSD sockets elsewhere.
The first ones may come with the DNS resolution of 0.6 and the TLS library of 0.8, like c-ares or OpenSSL, still to choose in decisions [0005](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0005-dns-resolution.md) and [0006](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0006-tls-library.md).
The build and development tools are listed in [docs/build.md](build.md).

## Deployment

The library ships as static and shared archives for Windows, macOS and Linux on x86_64 and arm64, with a CMake package and a pkg-config file.
It can also be built from its sources, with `FetchContent` for instance.
It lives in the application's process, and the application owns the loop. A context belongs to one thread at a time, and the allocator is global to the process.

## Points of failure

### An allocation fails

The function reports `VMNL_NET_ENOMEM`.

### Windows cannot start its sockets

`vmnl_net_context_create()` reports `VMNL_NET_FSYSTEM`, as each context starts Winsock, which [decision 0016](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0016-winsock-startup.md) explains.

### A buffer lacks free space

A flat or ring buffer makes `vmnl_net_buffer_prepare()` report `VMNL_NET_ENOBUFS`.
A dynamic buffer grows by 1.5 times, and a chunked buffer adds a 16 KiB chunk without moving its bytes.

### The application falls behind

The timers fire late, and each callback learns how late it runs.
A periodic timer that missed several deadlines fires once.

### The number of active timers grows

Starting a timer can walk the whole sorted list of [decision 0011](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0011-sorted-list-of-timers.md), so its worst cost grows with the number of active timers, while equal timeouts still insert at once from the back.
On the reference machine, a start costs 3.3 ns with deadlines in order, and 19 to 21 µs out of order with 32,000 active timers in a new process, up to 26 µs after repeated runs in the same process.

### Two threads use one context

A data race, since the context has no lock. Its documentation forbids it.

### The allocator is replaced while objects are alive or other threads run

Memory freed by the wrong allocator, or a data race. Its documentation forbids it.

## Structuring choices

- [0001 Socket model](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0001-socket-model.md)
- [0002 Cryptography](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0002-cryptography.md)
- [0005 DNS resolution](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0005-dns-resolution.md), proposed
- [0006 TLS library](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0006-tls-library.md), proposed
- [0007 No background thread](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0007-no-background-thread.md)
- [0008 Opaque handles](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0008-opaque-handles.md)
- [0009 Global allocator](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0009-global-allocator.md)
- [0010 Buffer operation tables](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0010-buffer-operation-tables.md)
- [0011 Sorted list of timers](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0011-sorted-list-of-timers.md)
- [0012 Timer structure](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0012-timer-structure.md), proposed
- [0014 Polling](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0014-polling.md), proposed
- [0015 Buffer view layout](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0015-buffer-view-layout.md)
- [0016 Winsock startup](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0016-winsock-startup.md)
- [0017 System socket](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0017-system-socket.md)
- [0018 Sends and receives](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0018-sends-and-receives.md)
- [0019 ICMP errors on Windows](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0019-icmp-errors-on-windows.md)
- [0020 Waiting on one socket](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0020-waiting-on-one-socket.md)
- [0021 Listener sockets](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0021-listener-sockets.md)
- [0022 Stream sockets](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0022-stream-sockets.md)
- [0023 Nagle's algorithm](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0023-nagle-algorithm.md)
- [0024 Behaviours across systems](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0024-behaviours-across-systems.md)
- [0025 Sends and receives with a buffer](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0025-sends-and-receives-with-a-buffer.md)
- [0026 Contiguous bytes and search](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0026-contiguous-bytes-and-search.md)
- [0027 Tests of answers that change](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0027-tests-of-answers-that-change.md)

## Data model

```mermaid
%%{init: {"theme": "neutral"}}%%
erDiagram
    ALLOCATOR ||--o{ CONTEXT : "allocates"
    ALLOCATOR ||--o{ TIMER : "allocates"
    ALLOCATOR ||--o{ BUFFER : "allocates"
    CONTEXT ||--o{ TIMER : "keeps active, sorted by deadline"
    BUFFER ||--o{ CHUNK : "chains, for a chunked buffer"
    BUFFER ||--o{ VIEW : "exposes for a write or a read"
    ALLOCATOR ||--o{ SOCKET : "allocates"
    SOCKET }o--o{ VIEW : "sends from or receives into"
    SOCKET }o--o{ BUFFER : "sends from or receives into"
```

- allocator, alive for the whole process, made of 3 function pointers
- context, created and destroyed by the application, one per thread, holding its active timers and the time of its last advance
- timer, created by the application and started in a context, holding one link, a callback and its data, a deadline and an interval
- buffer, created and destroyed by the application, with a capacity fixed for flat and ring buffers
- chunk, owned by a chunked buffer, holding 16 KiB
- view, given by a buffer for a write or a read and invalid once the buffer is destroyed, made of a pointer and a size
- socket, created and destroyed by the application while a context exists, or accepted by a listener, holding one system socket

The expected numbers of timers and buffers per context are not measured yet.

## Structures

The diagrams show how the types are built in C, and the linked decisions give the reasons.

### Buffers

A buffer starts with the operations of its type, chosen at its creation, as [decision 0010](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0010-buffer-operation-tables.md) explains.
A public function checks what all types share, then calls the operation, and an operation that a type lacks makes its function fail with `VMNL_NET_ENOTSUP`.
Flat, ring and dynamic buffers keep their bytes in a block apart from the buffer, so a resize keeps the address that the application holds. A chunked buffer chains its chunks in an intrusive list.

```mermaid
%%{init: {"theme": "neutral"}}%%
classDiagram
    direction LR

    class VmnlNetBufferOps {
        create()
        clear()
        resize()
        shrink()
        prepare()
        commit()
        data()
        make_contiguous()
        consume()
        destroy()
    }
    class VmnlNetBuffer {
        ops
        capacity
        size
    }
    class VmnlNetBufferContiguous {
        base
        offset
        pointer
    }
    class VmnlNetBufferChunked {
        base
        chunks
        commit_tail
    }
    class VmnlNetBufferChunk {
        link
        offset
        size
        bytes[]
    }

    VmnlNetBuffer --> VmnlNetBufferOps : ops
    VmnlNetBufferContiguous *-- VmnlNetBuffer : base, flat, ring and dynamic
    VmnlNetBufferChunked *-- VmnlNetBuffer : base, chunked
    VmnlNetBufferChunked o-- VmnlNetBufferChunk : chunks
```

### Sockets

Each family, datagram, stream and listener, has its own base, made of the operations of its type, as [decision 0001](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0001-socket-model.md) chose.
A type, like UDP or TCP, adds its system socket after the base. The system socket holds the handle, its address family, its type and two flags, as [decision 0017](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0017-system-socket.md) explains.
A listener gives each accepted connection the operations of the stream type that matches it, and an option that a type lacks makes its function fail with `VMNL_NET_ENOTSUP`.

```mermaid
%%{init: {"theme": "neutral"}}%%
classDiagram
    direction LR

    class VmnlNetSocketDatagram {
        ops
    }
    class VmnlNetSocketStream {
        ops
    }
    class VmnlNetSocketListener {
        ops
    }
    class VmnlNetSocketDatagramUdp {
        base
        socket
    }
    class VmnlNetSocketStreamTcp {
        base
        socket
    }
    class VmnlNetSocketListenerTcp {
        base
        socket
    }
    class VmnlNetSocketSystem {
        handle
        family
        type
        flags
    }

    VmnlNetSocketDatagramUdp *-- VmnlNetSocketDatagram : base
    VmnlNetSocketStreamTcp *-- VmnlNetSocketStream : base
    VmnlNetSocketListenerTcp *-- VmnlNetSocketListener : base
    VmnlNetSocketDatagramUdp *-- VmnlNetSocketSystem : socket
    VmnlNetSocketStreamTcp *-- VmnlNetSocketSystem : socket
    VmnlNetSocketListenerTcp *-- VmnlNetSocketSystem : socket
    VmnlNetSocketListenerTcp ..> VmnlNetSocketStreamTcp : accepts
```

A call goes through the operations of the type, then the system socket.

```mermaid
%%{init: {"theme": "neutral"}}%%
flowchart LR
    PUBLIC["vmnl_net_socket_stream_send_views()"] --> TYPE["vmnl_net_socket_stream_tcp_send()"]
    TYPE --> SYSTEM["vmnl_net_socket_system_send_to()"]
    SYSTEM --> OS["sendmsg() on POSIX, WSASendTo() on Windows"]
```
