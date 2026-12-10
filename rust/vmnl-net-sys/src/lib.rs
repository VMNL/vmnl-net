// SPDX-FileCopyrightText: 2026 Laszlo Serdet
// SPDX-License-Identifier: MIT

//! Raw bindings to vmnl-net 0.3.0, compiled from the sources bundled in this crate.
//!
//! Calls follow the contracts of the C public headers. In particular, handles
//! must remain live, views are invalidated by mutation, callbacks must not unwind,
//! and allocator replacement requires global exclusive access with no live objects.
//! Prefer `vmnl-net` for an interface that enforces ownership and borrowing.
// Generated C declarations preserve native identifiers, types and documentation.
// Handwritten adapters and tools still obey the workspace's full lint policy.
#[allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
#[allow(
    clippy::all,
    clippy::pedantic,
    reason = "bindgen owns native names, layouts and C documentation"
)]
#[allow(
    missing_docs,
    reason = "bindgen emits undocumented opaque C forward declarations"
)]
mod bindings {
    include!("../bindings/bindings.rs");
}

pub use bindings::*;
