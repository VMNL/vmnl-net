# Architecture

`vmnl-net` is a C11 network library shipped as a static and a shared library for Windows, macOS and Linux, on x86_64 and arm64.
The library runs no service or thread of its own.
Every function runs inside an application call, on the caller's thread, and a context serves one thread at a time.

## Layers

The library is built in layers, each module pointing to the ones it uses.
In the diagram below, solid lines show what is implemented and dotted ones what is planned, following the [roadmap](../README.md#roadmap).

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
    SOCKET --> CLOCK
    SOCKET --> ALLOCATOR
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
- context, created and destroyed by the application, used by one thread at a time, holding its active timers and the time of its last advance
- timer, created by the application and started in a context, holding one link, a callback and its data, a deadline and an interval
- buffer, created and destroyed by the application, with a capacity that only grows on its own for dynamic and chunked buffers
- chunk, owned by a chunked buffer, holding 16 KiB
- view, given by a buffer for a write or a read and invalid after any call that modifies the buffer, made of a pointer and a size
- socket, created and destroyed by the application while a context exists, or accepted by a listener, holding one system socket

The expected numbers of timers and buffers per context are not measured yet.

## Structures

The diagrams show how the types are built in C, and the linked decisions give the reasons.

### Buffers

A buffer starts with the operations of its type, chosen at its creation, as [decision 0010](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0010-buffer-operation-tables.md) explains.
A public function checks what all types share, then calls the operation.
A flat buffer has no resize and no shrink, so these functions fail with `VMNL_NET_ENOTSUP`.
Flat and dynamic buffers have no operation to make their bytes contiguous, as they always are, so the function gives its view at once.
Flat, ring and dynamic buffers keep their bytes in a block apart from the buffer, so the resize of a ring or dynamic buffer keeps the address that the application holds.
A chunked buffer chains its chunks in an intrusive list.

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

Each family, datagram, stream and listener, has its own base that holds the operations of its type, as [decision 0001](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0001-socket-model.md) chose.
The datagram and stream bases also hold the receive limit, as [decision 0025](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0025-sends-and-receives-with-a-buffer.md) chose.
A type, like UDP or TCP, adds its system socket after the base.
The system socket holds the handle, its address family, its type and two flags, as [decision 0031](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0031-system-socket.md) explains.
A listener gives each accepted connection the operations of the stream type that matches it.
An option that a type lacks makes its function fail with `VMNL_NET_ENOTSUP`.

```mermaid
%%{init: {"theme": "neutral"}}%%
classDiagram
    direction LR

    class VmnlNetSocketDatagram {
        ops
        receive_limit
    }
    class VmnlNetSocketStream {
        ops
        receive_limit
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

Starting a timer can walk the whole sorted list of [decision 0011](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0011-sorted-list-of-timers.md), so its worst cost grows with the number of active timers.
Timers with equal timeouts still insert at once from the back.

### Two threads use one context

A data race happens, as the context has no lock.
The documentation of the context forbids it.

### The allocator is replaced while objects are alive or other threads run

Memory is freed by the wrong allocator, or a data race happens.
The documentation of the allocator forbids it.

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
- [0017 System socket](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0017-system-socket.md), superseded by 0031
- [0018 Sends and receives](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0018-sends-and-receives.md), superseded by 0032
- [0019 ICMP errors on Windows](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0019-icmp-errors-on-windows.md), superseded by 0033
- [0020 Waiting on one socket](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0020-waiting-on-one-socket.md)
- [0021 Listener sockets](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0021-listener-sockets.md)
- [0022 Stream sockets](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0022-stream-sockets.md), superseded by 0029
- [0023 Nagle's algorithm](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0023-nagle-algorithm.md)
- [0024 Behaviors across systems](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0024-behaviors-across-systems.md), superseded by 0030
- [0025 Sends and receives with a buffer](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0025-sends-and-receives-with-a-buffer.md)
- [0026 Contiguous bytes and search](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0026-contiguous-bytes-and-search.md)
- [0027 Tests of answers that change](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0027-tests-of-answers-that-change.md)
- [0029 Connection of stream sockets](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0029-connection-of-stream-sockets.md)
- [0030 Behaviors across systems](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0030-behaviors-across-systems.md)
- [0031 System socket](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0031-system-socket.md)
- [0032 Sends and receives](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0032-sends-and-receives.md)
- [0033 ICMP errors on Windows](https://github.com/VMNL/vmnl-net/blob/main/docs/decisions/0033-icmp-errors-on-windows.md)
