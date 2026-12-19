<div align="center">

# VMNL / Network

**Networking library in C**

TCP and UDP today, then serialization, reliable UDP (RUDP) and socket polling, for games and real-time applications.

<br>

![C11](https://img.shields.io/badge/C11-A8B9CC?style=for-the-badge&logo=c&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.28%2B-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-0078D6?style=for-the-badge)
![macOS](https://img.shields.io/badge/macOS-000000?style=for-the-badge&logo=apple&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black)

<br>

[![CI](https://img.shields.io/github/actions/workflow/status/VMNL/vmnl-net/ci.yml?style=flat-square&label=CI)](https://github.com/VMNL/vmnl-net/actions/workflows/ci.yml)
[![License](https://img.shields.io/github/license/VMNL/vmnl-net?style=flat-square)](https://github.com/VMNL/vmnl-net/blob/main/LICENSE)
![Repo size](https://img.shields.io/github/repo-size/VMNL/vmnl-net?style=flat-square)
![Stability](https://img.shields.io/badge/stability-experimental-orange?style=flat-square)

</div>

---

> [!WARNING]
> **Work in progress.** Anything can change without notice until `1.0.0`, so use it at your own risk.

## Table of Contents

- [Overview](#overview)
- [Technical Documentation](#technical-documentation)
- [Installation](#installation)
- [Roadmap](#roadmap)
- [Author](#author)
- [License](#license)

## Overview

`vmnl_net` is a cross-platform networking library written in C11.
It exposes the same non-blocking API on Windows, macOS and Linux, over the native sockets of each system, and builds higher-level protocols and services on top of it.
It is developed as the networking module of the [VMNL](https://github.com/VMNL) project and can be used on its own from any C or C++ application.

### Is it for you?

A multiplayer game needs several network layers, with UDP for the gameplay, reliable UDP for the events that must arrive, TCP and HTTP for the services around it, and chat/voice between the players.
Most libraries cover one of them, so a game combines several, each with its own threads, allocator and error codes.
`vmnl_net` aims to cover them all in one C library, and a real-time application that needs only some of them takes just those.

Made for:

- Applications that want a library easy to bind from Rust, C# or Python, through opaque handles and objects
- Applications that need several network features, like TCP, UDP, reliable UDP, HTTP and voice
- Developers who do not want to manage threads and synchronization primitives for their network stack
- Developers who want to avoid the invalid memory states that completion-based APIs often cause

Not made for:

- One set of connections on several cores
- Thousands of sockets on Windows
- Games hosted by a player at home, as hole punching is not planned
- Windows before Windows 10 version 2004

> [!TIP]
> New to network programming? Start with the [getting started guide](https://vmnl.github.io/vmnl-net/getting_started.html), which follows the life of a socket through the examples, block by block.

## Technical Documentation

The CI generates the API reference with Doxygen from the public headers and publishes it on [GitHub Pages](https://vmnl.github.io/vmnl-net/).
The API reference and the [getting started guide](https://vmnl.github.io/vmnl-net/getting_started.html) show how to use the library.
The files below explain its design to contributors.

The papers, articles, RFCs and docs the library is built on are listed in [docs/references.md](docs/references.md).
The technical watch behind its design choices is logged, with dates, in [docs/watch.md](docs/watch.md).
The architecture of the library is described in [docs/architecture.md](docs/architecture.md).
Its structuring decisions are recorded in [docs/decisions](https://github.com/VMNL/vmnl-net/tree/main/docs/decisions).

## Installation

### From GitHub releases

Each release ships a static and a shared prebuilt archive for Windows, macOS and Linux, on x86_64 and arm64.
Both contain the headers, the CMake package and the pkg-config file, plus the man pages on macOS and Linux.
Download them from the [releases page](https://github.com/VMNL/vmnl-net/releases).

Extract the archive with `tar`, which ships with Windows, macOS and Linux:

```sh
tar -xzf vmnl_net-v0.3.0-linux-x86_64-static.tar.gz
```

It creates a folder named after the archive, with `include/` and `lib/`, plus `bin/` for the Windows DLL and `share/man/` for the man pages on macOS and Linux.
The extracted folder is a prefix, like the folder that `cmake --install` fills.

### From sources

With the [requirements](docs/build.md#requirements) of the build guide, clone and build the static library:

```sh
git clone https://github.com/VMNL/vmnl-net.git
cd vmnl-net
cmake --workflow --preset release
```

Or the shared library:

```sh
git clone https://github.com/VMNL/vmnl-net.git
cd vmnl-net
cmake --preset release -DBUILD_SHARED_LIBS=ON
cmake --build --preset release
```

`cmake --install build/release --config Release` installs it, with administrator rights, into `/usr/local` on macOS and Linux and `C:/Program Files/vmnl_net` on Windows.
Add `--prefix <folder>` to install it into a folder of your own instead.
It installs no man pages, which come with the archives only.
[docs/build.md](docs/build.md) explains how to generate them from the sources.

The other presets, for the tests, the sanitizers, the coverage, the mutation testing, the benchmarks and the documentation, are listed in [docs/build.md](docs/build.md).

### Using the library

With `FetchContent`, CMake downloads and builds the library along with your project, so there is nothing to install:

```cmake
include(FetchContent)

FetchContent_Declare(vmnl_net
  GIT_REPOSITORY https://github.com/VMNL/vmnl-net.git
  GIT_TAG v0.3.0
)
FetchContent_MakeAvailable(vmnl_net)

target_link_libraries(my_app PRIVATE vmnl::net)
```

Built this way, or with `add_subdirectory`, the library leaves out its tests and examples, and generates no install rules unless `VMNL_NET_INSTALL` is `ON`.

Installed, the library is found with `find_package` in your `CMakeLists.txt`:

```cmake
find_package(vmnl_net 0.3 REQUIRED)
target_link_libraries(my_app PRIVATE vmnl::net)
```

`find_package` searches the default folders of `cmake --install`.
A prefix of your own, like an extracted archive or a `--prefix` folder, goes into `CMAKE_PREFIX_PATH` when you configure your project, like `cmake -B build -DCMAKE_PREFIX_PATH=<prefix>`.

Without CMake, pkg-config finds it as `vmnl-net`:

```sh
export PKG_CONFIG_PATH=<prefix>/lib/pkgconfig
cc main.c $(pkg-config --cflags --libs vmnl-net) -o main
```

With the static library, use `pkg-config --static --libs`, which adds the system libraries it needs, like `ws2_32` on Windows.

With the shared library, the program must find it at run time.
Copy `bin/vmnl_net.dll` next to the executable on Windows, or add `-Wl,-rpath,<prefix>/lib` on macOS and Linux.

Include the header of each module you use, such as `<vmnl/net/buffer.h>`.
The [API reference](https://vmnl.github.io/vmnl-net/topics.html) describes every module, and the [getting started guide](https://vmnl.github.io/vmnl-net/getting_started.html) builds a first program step by step.

## Roadmap

Each version keeps its target month, and gets its release date once it is implemented, documented and tested on Windows, macOS and Linux.

| Version | Content | Target | Release |
| --- | --- | --- | --- |
| `0.1.0` | Build system, CI and packaging; core: library context, error codes and custom allocator | October 2026 | October 4, 2026 |
| `0.2.0` | Dynamic and ring byte buffers; monotonic clock and application-driven timers | November 2026 | October 11, 2026 |
| `0.3.0` | Flat and chunked buffers, reworked buffer API and timers; non-blocking socket wrapper over Winsock2 and BSD sockets, TCP and UDP sockets | December 2026 | December 19, 2026 |
| `0.4.0` | Serialization: bit packing, fixed-size and variable-length integers, with bounds checking | January 2027 |  |
| `0.5.0` | Reliable UDP: connections, sequenced unreliable channels, ordered reliable channels with acknowledgments and retransmission, round-trip time and packet loss statistics | March 2027 |  |
| `0.6.0` | Polling for many sockets with WSAPoll, kqueue or epoll and DNS resolution to IPv4 and IPv6; the last `0.6.x` is the beta | April 2027 |  |
| `0.7.0` | Fragmentation of reliable messages larger than the path MTU | June 2027 |  |
| `0.8.0` | HTTP/1.1 client ([RFC 9112](https://www.rfc-editor.org/rfc/rfc9112)) and HTTPS | October 2027 |  |
| `0.9.0` | Text chat over reliable channels and voice chat over unreliable channels | November 2027 |  |
| `0.10.0` | Encrypted traffic between clients and servers | December 2027 |  |
| `1.0.0` | First stable release, with a stable C ABI | February 2028 |  |

## Author

[Laszlo Serdet](https://github.com/lszsrd), networking lead of VMNL.

## License

Released under the [MIT License](https://github.com/VMNL/vmnl-net/blob/main/LICENSE).
