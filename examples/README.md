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

Build them like the other examples (they link against the ported
library), or compile directly with the toolchain file's qcc against
`libopen62541.a` (`-lsocket -lm`). The debugging story behind this demo
— including a genuine registration abort in the one-shot data-source
API on QNX — is in `docs/QNX-NOTES.md`.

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
