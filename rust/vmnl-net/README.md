# vmnl-net

Safe, headless access to the native vmnl-net buffers, clock, contexts and timers.

- [Public API and examples](https://docs.rs/vmnl-net)
- [Ownership, FFI invariants and native limitations](docs/safety.md)
- [Workspace build and validation guide](https://github.com/VMNL/vmnl-net/blob/main/docs/rust.md)

Requires Rust >= 1.85, CMake >= 3.28 and a C11 compiler.
The native library is bundled and linked statically; normal builds do not require libclang.
