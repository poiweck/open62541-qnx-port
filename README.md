# open62541 for QNX 8.0 — Port & QEMU Verification

A port-and-verify project that brings the [open62541](https://github.com/open62541/open62541)
open-source OPC UA stack (upstream release **v1.5.10**) to **QNX SDP 8.0**,
with a reproducible build, a QEMU x86_64 target image, and an OPC UA
server/client demonstration running on QNX.

Upstream classifies QNX as a **Tier 3** architecture (no CI, no maintainer
test access — see `arch/README.md` in upstream). This project verifies and
fixes the QNX build on the current stable release, and documents everything
needed to reproduce it.

## Category
Open-Source Contribution & Ports (QNX Global Hackathon)

## Layout
- `scripts/fetch-upstream.sh` — clones the pinned upstream release
- `scripts/apply-patches.sh` — applies the QNX patches to the upstream tree
- `scripts/build-qnx.sh` — cross-builds for QNX 8.0 (x86_64) with the SDP toolchain
- `scripts/run-qemu.sh` — boots the QNX QEMU image with networking + OPC UA port forward
- `patches/` — QNX-specific patches against the pinned upstream release
- `examples/` — the QEMU demo (upstream tutorial server + client running on QNX)
- `docs/` — build/run instructions and porting notes

## Upstream
- Project: https://github.com/open62541/open62541
- Pinned release: v1.5.10
- License: Mozilla Public License 2.0 (upstream); this port follows the same license.

## Status (2026-12-05)
- Native (Linux) baseline build of v1.5.10 verified.
- QNX SDP 8.0 installed and licensed; full cross-build for QNX 8.0 x86_64
  (library + all examples) succeeds at 100% with five small patches
  (`patches/`).
- Runtime verified in a QNX 8.0 QEMU guest: the tutorial OPC UA server
  listens on port 4840 and the tutorial client completes a full
  SecureChannel + session + Read round-trip (`examples/README.md`).
