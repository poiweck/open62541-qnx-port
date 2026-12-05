# QNX porting notes (from source audit of upstream v1.5.10, 2026-12-05)

Upstream state: QNX is Tier 3 in `arch/README.md` (no CI, no maintainer HW access).

Existing QNX accommodations found in `arch/posix`:
- `UA_HAVE_EPOLL` is defined only for Linux (`eventloop_posix.h`), so on QNX the
  EventLoop uses the select()-based path. No epoll port needed.
- `signalfd` in `eventloop_posix_interrupt.c` is compiled only under
  `UA_HAVE_EPOLL`; the QNX path uses the non-signalfd interrupt handling.
- Self-pipe: `pipe2(O_NONBLOCK)` is replaced by `pipe()` + `fcntl(O_NONBLOCK)`
  under `__QNX__` (`eventloop_posix.{h,c}`).
- In `arch/posix/eventloop_posix.h`, the bundled `open62541_queue.h` is
  already guarded out under `__QNX__` — but upstream never includes the
  system `<sys/queue.h>` in its place, so the TAILQ macros the EventLoop
  uses are undefined on QNX. Patch `0002` adds the missing include
  (see "What the qcc build actually found" below).

Expected Phase 2 friction points (identified in the source audit; the
outcome of each is recorded below it, from the qcc build and the QEMU
runtime verification):
1. CMake toolchain file for qcc (SDP 8.0 ships qnxsdp-env.sh; a toolchain
   file must set CMAKE_SYSTEM_NAME=QNX and the qcc/q++ compilers).
   **Outcome: verified** — `cmake/qnx-x86_64-toolchain.cmake` in this
   repository; the full build (library + all examples) completes under
   qcc 12.2.0.
2. `getifaddrs` use in `eventloop_posix_udp.c` (multicast discovery) — verify
   availability/semantics in QNX 8.0 libc.
   **Outcome: verified at build level** — the file compiles unmodified;
   QNX 8.0 libc provides `getifaddrs` and no patch was needed. UDP
   multicast discovery semantics were not separately exercised at
   runtime (the verified guest traffic was TCP).
3. Plugin filesystem access + clock sources under `plugins/` — POSIX, expected OK.
   **Outcome: verified** — the plugin sources build unmodified, and the
   guest run read a correct `ServerStatus.CurrentTime` from the server.
4. Test suite (`tests/`) uses Check framework; decide subset to run under QEMU.
   **Outcome: deferred** — the Check-based unit test suite was not run
   under QEMU; runtime verification used the tutorial pair and the
   custom demo instead.
5. Threading: QNX pthread is POSIX-compliant; `UA_ENABLE_SUBSCRIPTIONS` etc.
   expected to work, but timing/timer behavior on QEMU needs a smoke test.
   **Outcome: verified in part** — QNX pthreads run the server,
   including its 1 s repeated-callback timer (exercised continuously by
   the custom demo), without issues. A dedicated client-side
   subscription smoke test remains deferred.

## What the qcc build actually found (2026-12-05)

The full build (library + all examples, qcc 12.2.0, QNX 8.0 x86_64) needed
exactly four patch files (five logical fixes) — see `patches/`:

- The queue-header gap predicted above was real: `eventloop_posix.h`
  skipped the bundled `open62541_queue.h` under `__QNX__` without
  including the system `<sys/queue.h>` in its place, leaving the TAILQ
  macros undefined; patch `0002` adds that include.
- `-lpthread` / `-lrt` do not exist as separate libraries on QNX (both are
  in libc); the main CMakeLists and the examples' own link flags both added
  them unconditionally for POSIX.
- The network code needs an explicit `-lsocket` on QNX.
- One PubSub realtime example relied on `<netinet/in.h>` / `<arpa/inet.h>`
  being included transitively; QNX headers do not do that.

Runtime notes from the QEMU verification:

- The stock `mkqnximage` QEMU image starts networking only if a virtio-net
  device is attached (interface `vtnet0`); without it, boot logs
  "no valid interfaces found" and sshd is unreachable.
- With networking up, the guest gets `10.0.2.15` (QEMU user networking) and
  can reach the host at `10.0.2.2` — handy for copying binaries in with the
  guest's `curl`.
- Example pairing in v1.5.10: `examples/client.c` uses username auth
  (`UA_Client_connectUsername`), `tutorial_client_firststeps` is anonymous.
  The anonymous tutorial pair completes a full session + Read round-trip in
  the guest (see `examples/README.md`).

## Custom demo: QNX system values over OPC UA (2026-12-05)

`examples/qnx_system_server.c` publishes live QNX system values
(Hostname, OSRelease, MonotonicSeconds, OnlineCPUs, FreeDiskBytes) as
OPC UA variable nodes, refreshed once per second by a repeated server
callback; `examples/qnx_system_client.c` reads them twice, two seconds
apart. Verified end to end in the guest (MonotonicSeconds advances by
exactly the read interval; the server stays up across reads).

Debugging log — three server crashes during development, all root-caused
with control experiments (the tutorial server stayed healthy throughout):

1. `UA_Server_addDataSourceVariableNode()` (the one-shot API) aborts
   during node registration on QNX. The two-step equivalent
   (`UA_Server_addVariableNode` + `UA_Server_setVariableNode_dataSource`)
   registers fine. Status: reproduced with a minimal program; root cause
   inside the combined registration path not yet identified.
2. The first client Read of a data-source (callback) node killed the
   server. Root cause was a bug in the demo code, not in open62541:
   the read callbacks used the shallow `UA_Variant_setScalar()` with
   stack locals, so the server later cleared a value pointing into a
   returned stack frame. Publishing values with
   `UA_Variant_setScalarCopy()` (owned copies) is the correct pattern.
3. The same ownership bug in a repeated-callback refresh
   (`setScalar` + `UA_Variant_clear` after `UA_Server_writeValue`)
   corrupted the heap and aborted the server a few ticks in. Control
   matrix in the guest: empty timer callback OK; timer + writeValue of
   Double / Int32 / UInt64 OK; the failures tracked exactly the
   setScalar+clear misuse. Fixed by setScalarCopy throughout.

QNX libc facts found along the way:

- `sysconf(_SC_PHYS_PAGES)` and `sysconf(_SC_AVPHYS_PAGES)` both return
  -1 on QNX 8.0; there is no portable sysconf route to RAM size. The
  demo publishes free disk space instead: `statvfs("/")` reports the
  read-only boot image (0 free); use the writable partition
  (`statvfs("/data")`).
- The QEMU image's `/data` partition is only 63 MB. Core dumps from
  crashed processes accumulate under `/data/var/dumper/` and fill it
  (observed: ~42 MB of cores); clean them out when the disk fills.
- Large file transfers into the guest over QEMU user networking can
  truncate silently; fetch binaries in 256 KB chunks and concatenate.
