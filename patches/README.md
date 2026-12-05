# Patches

QNX-specific patches against upstream open62541 v1.5.10, applied in order by
`scripts/apply-patches.sh`. Four files, five logical fixes — each one was
required to get the full build (library + all examples) through qcc:

1. `0001-cmake-qnx-socket-libs.patch` — `CMakeLists.txt`: on QNX, do not add
   `-lpthread` / `-lrt` (both are part of libc on QNX), and link `-lsocket`
   for the network code.
2. `0002-eventloop-posix-sys-queue.patch` — `arch/posix/eventloop_posix.h`:
   include the system `<sys/queue.h>` under `__QNX__` instead of the bundled
   `open62541_queue.h`, whose TAILQ macros collide with QNX's own.
3. `0003-examples-qnx-no-librt.patch` — `examples/CMakeLists.txt`: guard the
   examples' direct `-lrt` link flag so it is not used on QNX.
4. `0004-pubsub-rt-inet-headers.patch` —
   `examples/pubsub_realtime/server_pubsub_subscribe_rt_state_machine.c`:
   include `<netinet/in.h>` and `<arpa/inet.h>` explicitly (the example relied
   on them being pulled in transitively, which does not happen with QNX
   headers).
