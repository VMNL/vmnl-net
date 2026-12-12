# 0027 Tests of answers that change

- Date: December 13, 2026
- Status: accepted

**Context and problem**

The tests of the sockets check the answer of each system, like the error of a connect after a refused connection. The runners of GitHub run macOS 26.7.3, while a local Mac ran macOS 26.5.1. Seven tests failed on the runners only, and a probe of raw system calls on the runners showed why, as the [research log](../watch.md) records.

- After a refused connection, a new connect gave `EISCONN` on macOS 26.7.3. macOS 26.5.1 gave `ECONNREFUSED` while no call read the error, then `EINVAL`.
- A broadcast failed with `EHOSTUNREACH` on the runners, and with `EPIPE` on a connected socket, even with `SO_BROADCAST`. A local Mac gave `EACCES` without the option. The network of the runners causes it.
- A wait for the connection on a socket whose send buffer was full saw room come back on the runners, in 3 runs of 3 on arm64 over IPv6, and 3 runs of 6 on x86-64. macOS grows the send buffer on its own. Fixed buffer sizes made room come back in almost every fill on a local Mac.

A test that checks such an answer fails when the system or the machine changes, while the library did not.

**Options considered**

1. Keep the exact answers in the tests, and list them for each version and each network.
2. Check only what stays the same across versions and networks, like the success or the failure of the call, and keep the exact answers in the research log.

**Option chosen**

Option 2.

- A test checks an exact error where the library gives it, and where the systems give it the same way on every version tested.
- Elsewhere, a test checks that the call succeeds or fails, as the header states.
- A case that no test reaches the same way at each run stays documented without a test, like the rare conditions of [decision 0024](0024-behaviours-across-systems.md).
- A header names an error of the system only when it does not change between versions. The other errors fall under "Any other translated system error".
- The research log keeps the exact answers, with the system, its version and the machine.

**Reason**

The tests check the library, and the library passes these answers on without reading them. A test that fails on a new version then points to the system, not to the library, and blocks a change that broke nothing.
Listing the answers of each version would grow with each release, and the network of a machine cannot be listed in advance.

**Consequences**

- The three tests of a connect after a refused connection check that the connect succeeds on Windows only, and that its error matches its result.
- The three tests of a broadcast without the option check that the send fails, without the error.
- The test of the wait with a full send buffer is removed. The header of the stream sockets keeps the remark.
- The header of the stream sockets no longer names `EINVAL` for macOS after a failed connection, and names `ECONNREFUSED` for Linux only.
- A test that fails on the runners only goes through a probe of raw system calls before it changes.
