# vmnl-net-sys

Raw Rust bindings for all 31 public functions of the bundled vmnl-net 0.3.0 C library.

- [Public C API](https://vmnl.github.io/vmnl-net/topics.html)
- [Rust declarations](https://docs.rs/vmnl-net-sys)
- [Build, regeneration and ABI verification](https://github.com/VMNL/vmnl-net/blob/main/docs/rust.md)

The package manifest is at the repository root to bundle existing native sources without copying or modifying them.
Compilation requires CMake >= 3.28 and a C11 compiler.
Normal builds use versioned bindings; explicit regeneration requires libclang.
