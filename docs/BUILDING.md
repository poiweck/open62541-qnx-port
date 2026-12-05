# Building for QNX 8.0

## Prerequisites
- Linux host (x86_64) with QNX SDP 8.0 installed via QNX Software Center
  (QNX Everywhere non-commercial license). The SDP installation directory
  is referred to below as `$QNX800` (set it to wherever the SDP was
  installed, e.g. `QNX800=/opt/qnx800`)
- QEMU (qemu-system-x86_64) for the target run
- cmake >= 3.13, git

## Steps (all verified 2026-12-05)
1. `./scripts/fetch-upstream.sh` — clones open62541 v1.5.10 into `upstream/`
2. `./scripts/apply-patches.sh` — applies the four QNX patches in `patches/`
3. Configure & build:
   `export QNX800=/path/to/qnx800`
   `./scripts/build-qnx.sh` — sources `qnxsdp-env.sh`, then cmake with the
   QNX toolchain file (`cmake/qnx-x86_64-toolchain.cmake`),
   UA_ARCHITECTURE=posix, examples on. Result: library + all examples build
   to 100% under qcc 12.2.0.
4. Run in QEMU:
   - Build a guest image with the SDP's `mkqnximage --type=qemu --arch=x86_64`
     (the stock image starts sshd and expects a virtio-net device, `vtnet0`).
   - Boot it with `scripts/run-qemu.sh`, passing the mkqnximage output
     directory via `QNXVM_DIR`:
     `QNXVM_DIR=/path/to/vm-output ./scripts/run-qemu.sh`
     (adds virtio-net + port forwards 2222→22 and 4840→4840, and a
     serial console on telnet port 4444).
   - Copy the binaries into the guest: serve the build output directory
     on the host (`cd build-qnx/bin/examples && python3 -m http.server 8899`)
     and fetch the files from inside the guest with its `curl` (the build
     host is reachable from the guest at `10.0.2.2`, i.e.
     `http://10.0.2.2:8899/<file>`). Large binaries can truncate silently
     over QEMU user networking, so split them into 256 KB chunks on the
     host (`split -b 256k <binary> chunks/<name>.`), fetch every chunk,
     and concatenate them in the guest
     (`cat <name>.?? > <name>; chmod +x <name>`). Then run the server and
     client as described in `examples/README.md`.
5. Custom demo (optional): `examples/qnx_system_server.c` and
   `examples/qnx_system_client.c` are not part of the upstream CMake
   build; compile them directly against the ported library (SDP
   environment sourced, from the repository root) and transfer them as
   in step 4 — the exact commands are in `examples/README.md`.

## Native (Linux) baseline
Verified 2026-12-05 on the build host: upstream v1.5.10 configures and builds
cleanly (`-DUA_BUILD_EXAMPLES=ON`), and `bin/examples/server_mainloop` starts
and serves on opc.tcp://localhost:4840.
