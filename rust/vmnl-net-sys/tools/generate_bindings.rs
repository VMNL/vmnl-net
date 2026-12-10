// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Explicit regeneration and verification of the public native bindings.

use std::{env, error::Error, fmt::Write, fs, io, path::PathBuf};

#[derive(Debug)]
struct RustdocComments;

impl bindgen::callbacks::ParseCallbacks for RustdocComments {
    fn process_comment(&self, comment: &str) -> Option<String> {
        // Mark C examples as C so rustdoc does not interpret array subscripts
        // as Rust links or try to compile native examples as Rust doctests.
        Some(
            comment
                .replace("\\code", "\n```c\n")
                .replace("\\endcode", "\n```\n"),
        )
    }
}

#[allow(
    clippy::print_stdout,
    reason = "the explicit verification tool reports success to its caller"
)]
fn main() -> Result<(), Box<dyn Error>> {
    let is_check = env::args().skip(1).any(|arg| arg == "--check");
    let modules = [
        "allocator",
        "buffer",
        "clock",
        "context",
        "error",
        "timer",
        "version",
    ];
    let mut headers = modules
        .map(|module| format!("#include <vmnl/net/{module}.h>\n"))
        .concat();
    // bindgen does not evaluate UINT32_C/UINT64_C macro invocations by itself.
    // Project them into typed constants in memory; Clang still evaluates the
    // original public definitions, including their exact integer widths.
    for module in modules {
        let header = fs::read_to_string(
            PathBuf::from(env!("VMNL_NET_INCLUDE_DIR")).join(format!("vmnl/net/{module}.h")),
        )?;
        for line in header.lines() {
            let mut words = line.split_whitespace();
            if words.next() != Some("#define") {
                continue;
            }
            let Some(name) = words.next() else { continue };
            let Some(value) = words.next() else { continue };
            let ty = if value.starts_with("UINT32_C(") {
                "uint32_t"
            } else if value.starts_with("UINT64_C(") {
                "uint64_t"
            } else {
                continue;
            };
            writeln!(headers, "/** Value of `{name}` from the public headers. */\nstatic const {ty} {name}_BINDGEN_VALUE = {name};")?;
        }
    }
    // An in-memory translation unit: no C/header files are generated.
    let bindings = bindgen::Builder::default()
        .header_contents("vmnl-public.h", &headers)
        .clang_arg(format!("-I{}", env!("VMNL_NET_INCLUDE_DIR")))
        .clang_arg("-std=c11")
        .allowlist_function("vmnl_net_.*")
        .allowlist_type("VmnlNet.*")
        .allowlist_var("VMNL_NET_.*")
        .use_core()
        .generate_comments(true)
        .parse_callbacks(Box::new(RustdocComments))
        .derive_debug(false)
        .layout_tests(true)
        .merge_extern_blocks(true)
        .formatter(bindgen::Formatter::Rustfmt)
        .generate()?
        .to_string()
        .replace("_BINDGEN_VALUE", "");
    let path =
        PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("rust/vmnl-net-sys/bindings/bindings.rs");
    if is_check {
        if fs::read_to_string(path)? != bindings {
            return Err(io::Error::other("bindings differ: run generate-bindings").into());
        }

        println!("Public headers, signatures, constants and layouts match the versioned bindings.");
    } else {
        fs::write(path, bindings)?;
    }
    Ok(())
}
