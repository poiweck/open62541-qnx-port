# QNX porting notes (from source audit of upstream v1.5.10, 2026-12-05)

Upstream state: QNX is Tier 3 in `arch/README.md` (no CI, no maintainer HW access).

Existing QNX accommodations found in `arch/posix`:
- `UA_HAVE_EPOLL` is defined only for Linux (`eventloop_posix.h`), so on QNX the
  EventLoop uses the select()-based path. No epoll port needed.
- `signalfd` in `eventloop_posix_interrupt.c` is compiled only under
  `UA_HAVE_EPOLL`; the QNX path uses the non-signalfd interrupt handling.
- Self-pipe: `pipe2(O_NONBLOCK)` is replaced by `pipe()` + `fcntl(O_NONBLOCK)`
  under `__QNX__` (`eventloop_posix.{h,c}`).
- `open62541_queue.h` is skipped under `__QNX__` — QNX ships its own
  `<sys/queue.h>`; watch for TAILQ macro collisions in Phase 2.

Expected Phase 2 friction points (to confirm with the qcc build):
1. CMake toolchain file for qcc (SDP 8.0 ships qnxsdp-env.sh; a toolchain
   file must set CMAKE_SYSTEM_NAME=QNX and the qcc/q++ compilers).
2. `getifaddrs` use in `eventloop_posix_udp.c` (multicast discovery) — verify
   availability/semantics in QNX 8.0 libc.
3. Plugin filesystem access + clock sources under `plugins/` — POSIX, expected OK.
4. Test suite (`tests/`) uses Check framework; decide subset to run under QEMU.
5. Threading: QNX pthread is POSIX-compliant; `UA_ENABLE_SUBSCRIPTIONS` etc.
   expected to work, but timing/timer behaviour on QEMU needs a smoke test.

## What the qcc build actually found (2026-12-05)

The full build (library + all examples, qcc 12.2.0, QNX 8.0 x86_64) needed
exactly five small fixes — see `patches/`:

- The predicted TAILQ collision (note above) was real: the bundled queue
  header had to be skipped in favour of the system `<sys/queue.h>`.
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
