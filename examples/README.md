# Demo (verified 2026-12-05)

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
