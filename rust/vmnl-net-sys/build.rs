// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Native `CMake` build configuration for the bundled network library.

#![allow(
    clippy::print_stdout,
    reason = "Cargo build scripts communicate through stdout"
)]

use std::{env, error::Error, io, path::PathBuf, process::Command};

fn main() -> Result<(), Box<dyn Error>> {
    let target_os = env::var("CARGO_CFG_TARGET_OS")?;
    let target_arch = env::var("CARGO_CFG_TARGET_ARCH")?;
    if !matches!(target_os.as_str(), "linux" | "macos" | "windows")
        || !matches!(target_arch.as_str(), "x86_64" | "aarch64")
    {
        return Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "vmnl-net currently supports Linux, macOS and Windows on x86_64/aarch64",
        )
        .into());
    }

    println!("cargo:rerun-if-env-changed=CMAKE");
    let cmake = env::var_os("CMAKE").unwrap_or_else(|| "cmake".into());
    let output = Command::new(&cmake)
        .arg("--version")
        .output()
        .map_err(|error| {
            io::Error::new(
                error.kind(),
                format!("could not execute CMake: {error}; install CMake >= 3.28 or set CMAKE"),
            )
        })?;
    let version = String::from_utf8_lossy(&output.stdout);
    let numbers: Vec<u32> = version
        .split_whitespace()
        .nth(2)
        .unwrap_or("")
        .split('.')
        .take(2)
        .filter_map(|part| part.parse().ok())
        .collect();
    if !output.status.success() || numbers.len() != 2 || (numbers[0], numbers[1]) < (3, 28) {
        let message = format!(
            "vmnl-net requires CMake >= 3.28; found {version:?}. Install a newer version or set CMAKE."
        );
        return Err(io::Error::new(io::ErrorKind::Unsupported, message).into());
    }

    let root = PathBuf::from(env::var("CARGO_MANIFEST_DIR")?);
    for path in ["CMakeLists.txt", "cmake", "include", "src"] {
        println!("cargo:rerun-if-changed={path}");
    }
    let install = cmake::Config::new(&root)
        .define("BUILD_SHARED_LIBS", "OFF")
        .define("VMNL_NET_BUILD_TESTS", "OFF")
        .define("VMNL_NET_BUILD_EXAMPLES", "OFF")
        .define("VMNL_NET_BUILD_BENCHMARKS", "OFF")
        .define("VMNL_NET_BUILD_DOCS", "OFF")
        .define("VMNL_NET_INSTALL", "ON")
        .define("CMAKE_INSTALL_LIBDIR", "lib")
        .build();
    println!(
        "cargo:rustc-link-search=native={}",
        install.join("lib").display()
    );
    println!("cargo:rustc-link-lib=static=vmnl_net");
    println!("cargo:include={}", install.join("include").display());
    println!(
        "cargo:rustc-env=VMNL_NET_INCLUDE_DIR={}",
        install.join("include").display()
    );
    Ok(())
}
