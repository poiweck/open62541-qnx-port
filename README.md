# open62541 for QNX 8.0 — Port & QEMU Verification

A port-and-verify project that brings the [open62541](https://github.com/open62541/open62541)
open-source OPC UA stack (upstream release **v1.5.10**) to **QNX SDP 8.0**,
with a reproducible build, a QEMU x86_64 target image, and an OPC UA
server/client demonstration running on QNX.

Upstream classifies QNX as a **Tier 3** architecture (no CI, no maintainer
test access — see `arch/README.md` in upstream). This project verifies and
fixes the QNX build on the current stable release, and documents everything
needed to reproduce it.

## Demo

[![Demo video: live QNX system monitor over OPC UA](https://img.youtube.com/vi/_HNh9hN2oOw/hqdefault.jpg)](https://www.youtube.com/watch?v=_HNh9hN2oOw)

A custom OPC UA server running on QNX 8.0 in QEMU publishes live system
values as OPC UA nodes; the monitor client renders them as a live
dashboard, refreshed every second (uptime and the refresh counter
advancing in real time). Click the thumbnail for the full recording
(the Devpost page links the current cut).

```
  upstream open62541 v1.5.10
        |  scripts/fetch-upstream.sh
        v
  patches/ applied (4 patch files, 5 fixes) + cmake/ toolchain (qcc)
        |  scripts/build-qnx.sh  (QNX SDP 8.0, x86_64)
        v
  QEMU guest (QNX 8.0)  -- scripts/run-qemu.sh
        |-- qnx_system_server   publishes live QNX values as
        |                       OPC UA nodes, refreshed at 1 Hz
        |-- qnx_system_monitor  live dashboard client (this demo)
        '-- qnx_system_client   two-shot read client
```

## Category
Open-Source Contribution & Ports (QNX Global Hackathon)

## Layout
- `scripts/fetch-upstream.sh` — clones the pinned upstream release
- `scripts/apply-patches.sh` — applies the QNX patches to the upstream tree
- `scripts/build-qnx.sh` — cross-builds for QNX 8.0 (x86_64) with the SDP toolchain
- `scripts/run-qemu.sh` — boots the QNX QEMU image with networking + OPC UA port forward
- `cmake/` — CMake toolchain file for qcc (`qnx-x86_64-toolchain.cmake`)
- `patches/` — QNX-specific patches against the pinned upstream release
- `examples/` — the QEMU demos: the upstream tutorial server + client
  running on QNX, plus a custom QNX system-values server, a two-shot
  read client, and a live monitor dashboard client
- `docs/` — build/run instructions and porting notes

## Upstream
- Project: https://github.com/open62541/open62541
- Pinned release: v1.5.10
- License: Mozilla Public License 2.0 (upstream); this port follows the same license.

## Status (2026-12-05)
- Native (Linux) baseline build of v1.5.10 verified.
- QNX SDP 8.0 installed and licensed; full cross-build for QNX 8.0 x86_64
  (library + all examples) succeeds at 100% with four patch files
  (five logical fixes) in `patches/`.
- Runtime verified in a QNX 8.0 QEMU guest: the tutorial OPC UA server
  listens on port 4840 and the tutorial client completes a full
  SecureChannel + session + Read round-trip (`examples/README.md`).
- A custom demo (`examples/qnx_system_server.c` /
  `examples/qnx_system_client.c`) publishes live QNX system values as
  OPC UA nodes and is verified end to end in the guest.
- A live monitor client (`examples/qnx_system_monitor.c`) renders the
  same nodes as a 1 Hz ANSI dashboard (uptime formatted HH:MM:SS,
  online CPUs, free-disk gauge). Verified live in the guest: refresh
  counter #1–#5 with the monotonic clock advancing exactly 1.0 s per
  refresh (9513.2 s → 9517.2 s). Bringing the demo up
  surfaced an open finding: the one-shot
  `UA_Server_addDataSourceVariableNode()` API aborts during node
  registration on QNX (documented in `docs/QNX-NOTES.md`).
