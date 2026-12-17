# Security

To report a vulnerability, use the [Report a vulnerability](https://github.com/VMNL/vmnl-net/security/advisories/new) button of the Security tab on GitHub.

**Never report it in a public issue, a discussion or a pull request.**

## What Counts as a Vulnerability

This policy covers the code of this repository.
The library does not trust the bytes that peers send to its sockets.
A vulnerability is a way for these bytes to make the library do something that its documentation does not describe, like crash, read or write memory out of bounds, or slow down without limit.

The library trusts the application that calls it and the system it runs on.
A crash caused by an application that breaks a documented contract, like a NULL argument where none is accepted or a context used by two threads at once, is not a vulnerability.

## Reporting a Vulnerability

The button opens a private advisory, where the report is discussed and the fix prepared.
The advisory is published once a release carries the fix, so keep the vulnerability private until then.

Give as much of this information as you can:

- the kind of issue, like a buffer overflow, a use after free, an integer overflow or a crash on some received bytes
- the version, the tag or the commit, and the files and functions involved
- the system, the compiler and the build options, like the preset
- the steps to reproduce it, with the input that triggers it, like the bytes a peer sends
- a proof of concept, if possible
- the impact, and how an attacker could use it

vmnl-net is an open source student project with no bug bounty program, and the team answers each report as soon as it can.

## Supported Versions

Before `1.0.0`, only the latest release gets the fixes.
