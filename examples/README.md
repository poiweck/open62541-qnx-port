# Demos (verified 2026-12-05)

## Custom demo: live QNX system values over OPC UA

`qnx_system_server.c` / `qnx_system_client.c` (in this directory) publish
live QNX system values as OPC UA nodes, refreshed every second. Verified
output inside the QEMU guest:

```
Connected to QNX system server.
--- first read ---
Hostname            : noname
OSRelease           : QNX 8.0.0 (x86pc)
MonotonicSeconds    : 5679.229
OnlineCPUs          : 1
FreeDiskBytes       : 26034176
--- second read (2s later) ---
Hostname            : noname
OSRelease           : QNX 8.0.0 (x86pc)
MonotonicSeconds    : 5681.229
OnlineCPUs          : 1
FreeDiskBytes       : 31100928
```

Note: `FreeDiskBytes` is read live from the guest's writable `/data`
partition on every refresh, so it reflects the state of `/data` at the
moment of the read and varies from run to run (in the captured run it
grew between the two reads as other guest activity freed space).

### Building and running the custom demo

The two files are not part of the upstream CMake build. After steps 1–3
of `docs/BUILDING.md` (SDP environment sourced, library built), compile
them directly against the ported library, from the repository root:

```
qcc -Vgcc_ntox86_64 -O2 \
  -Iupstream/include -Iupstream/plugins/include -Ibuild-qnx/src_generated \
  examples/qnx_system_server.c -o build-qnx/bin/examples/qnx_system_server \
  build-qnx/bin/libopen62541.a -lsocket -lm
qcc -Vgcc_ntox86_64 -O2 \
  -Iupstream/include -Iupstream/plugins/include -Ibuild-qnx/src_generated \
  examples/qnx_system_client.c -o build-qnx/bin/examples/qnx_system_client \
  build-qnx/bin/libopen62541.a -lsocket -lm
```

(The include paths and link flags are the ones the CMake build itself
uses for the upstream examples.) Transfer both binaries into the guest
as described in `docs/BUILDING.md` step 4 — HTTP server on the host,
256 KB chunks, concatenated in the guest. Inside the guest the binaries
were run under the short names `qss` (server) and `qsc` (client) from
`/data/home/root`:

```
nohup ./qss > qss.log 2>&1 &
./qsc
```

The debugging story behind this demo — including a genuine registration
abort in the one-shot data-source API on QNX — is in
`docs/QNX-NOTES.md`.

### Live monitor client

`qnx_system_monitor.c` connects to the same server and renders the
nodes as a live dashboard, redrawn in place (ANSI) once per second:
uptime (the monotonic clock, formatted HH:MM:SS), online CPUs, and
free disk space with a bar gauge whose full scale is the guest's
64 MiB `/data` partition. Build it like the other two demo programs:

```
qcc -Vgcc_ntox86_64 -O2 \
  -Iupstream/include -Iupstream/plugins/include -Ibuild-qnx/src_generated \
  examples/qnx_system_monitor.c -o build-qnx/bin/examples/qnx_system_monitor \
  build-qnx/bin/libopen62541.a -lsocket -lm
```

Transfer it into the guest the same way (guest name `qsm`), keep the
server (`qss`) running, then start it. With no argument it runs until
Ctrl-C; a positive argument bounds the number of refreshes (used for
the demo recording):

```
./qsm        # live dashboard until Ctrl-C
./qsm 7      # seven refreshes, then exit
```

Verified live in the guest — five consecutive frames, refresh counter
and monotonic clock advancing exactly 1.0 s per refresh
(9513.2 s → 9517.2 s). One frame:

```
================================================================
  QNX SYSTEM MONITOR   live OPC UA telemetry   refresh #5
================================================================
  Hostname          : noname
  OS release        : QNX 8.0.0 (x86pc)
  Uptime            : 02:38:37  (monotonic 9517.2 s)
  Online CPUs       : 1
  Free disk (/data) :   24.8 MiB  [###########-------------------]
================================================================
  Server: opc.tcp://localhost:4840 - updates every 1 s - Ctrl-C to exit
```

## Upstream tutorial pair

The upstream tutorial examples, cross-built for QNX 8.0 and run inside the
QNX QEMU guest:

- Server: `tutorial_server_firststeps` — serves on `opc.tcp://<guest>:4840`
- Client: `tutorial_client_firststeps` — anonymous connect, reads the
  server's `ServerStatus.CurrentTime` node

Verified result inside the guest:

```
info/client  ActivateSession: Using UserTokenPolicy open62541-anonymous-policy-none#None
info/client  Client Status: ChannelState: Open, SessionState: Activated, ConnectStatus: Good
info/application  date is: 5-12-2026 8:39:49.691
```

i.e. a full OPC UA round-trip (SecureChannel + session + Read service)
between two QNX binaries on the QNX 8.0 microkernel.

Notes from the verification:

- `access_control_server` also starts and listens on 4840 in the guest.
- In upstream v1.5.10, `examples/client.c` connects with
  `UA_Client_connectUsername` ("user1"/"password"), while
  `tutorial_client_firststeps` uses an anonymous connect — pair the
  examples accordingly.
- Binaries were copied into the guest with `curl` from the build host
  (the guest reaches the host at `10.0.2.2` under QEMU user networking).
