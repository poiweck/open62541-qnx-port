/* Live monitor client for the QNX system information demo server.
 *
 * Connects anonymously to opc.tcp://localhost:4840 and re-renders a
 * small monitoring screen once per second (ANSI redraw in place):
 * hostname, OS release, uptime (derived from the monotonic-clock
 * node), online CPUs, and free disk space with a simple bar gauge.
 * Ctrl-C stops the monitor cleanly.
 *
 * Usage: qnx_system_monitor [max-refreshes]
 * With no argument the monitor runs until Ctrl-C. A positive
 * argument bounds the number of refreshes (handy for demos and
 * scripts); the monitor then exits on its own.
 *
 * License: MPL-2.0 (same as open62541).
 */
#include <open62541/client.h>
#include <open62541/client_config_default.h>
#include <open62541/client_highlevel.h>

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t running = 1;

static void onSigint(int sig) {
    (void)sig;
    running = 0;
}

/* Full scale of the free-disk bar gauge, in MiB. The demo guest's
 * /data partition is 64 MiB; raise this on larger disks. */
#define DISK_BAR_FULL_MIB 64.0
#define DISK_BAR_WIDTH 30

struct Snapshot {
    char hostname[64];
    char osRelease[96];
    double monotonicSeconds;
    int onlineCpus;
    unsigned long long freeDiskBytes;
};

static UA_Boolean readStringNode(UA_Client *client, const char *name,
                                 char *out, size_t outLen) {
    UA_Variant value;
    UA_Variant_init(&value);
    UA_StatusCode rc = UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, (char *)(uintptr_t)name), &value);
    UA_Boolean ok = (rc == UA_STATUSCODE_GOOD) &&
                    UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_STRING]);
    if(ok) {
        UA_String *s = (UA_String *)value.data;
        size_t n = s->length < outLen - 1 ? s->length : outLen - 1;
        memcpy(out, s->data, n);
        out[n] = '\0';
    }
    UA_Variant_clear(&value);
    return ok;
}

static UA_Boolean readDoubleNode(UA_Client *client, const char *name, double *out) {
    UA_Variant value;
    UA_Variant_init(&value);
    UA_StatusCode rc = UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, (char *)(uintptr_t)name), &value);
    UA_Boolean ok = (rc == UA_STATUSCODE_GOOD) &&
                    UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_DOUBLE]);
    if(ok)
        *out = *(UA_Double *)value.data;
    UA_Variant_clear(&value);
    return ok;
}

static UA_Boolean readInt32Node(UA_Client *client, const char *name, int *out) {
    UA_Variant value;
    UA_Variant_init(&value);
    UA_StatusCode rc = UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, (char *)(uintptr_t)name), &value);
    UA_Boolean ok = (rc == UA_STATUSCODE_GOOD) &&
                    UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_INT32]);
    if(ok)
        *out = *(UA_Int32 *)value.data;
    UA_Variant_clear(&value);
    return ok;
}

static UA_Boolean readUInt64Node(UA_Client *client, const char *name,
                                 unsigned long long *out) {
    UA_Variant value;
    UA_Variant_init(&value);
    UA_StatusCode rc = UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, (char *)(uintptr_t)name), &value);
    UA_Boolean ok = (rc == UA_STATUSCODE_GOOD) &&
                    UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_UINT64]);
    if(ok)
        *out = *(UA_UInt64 *)value.data;
    UA_Variant_clear(&value);
    return ok;
}

static UA_Boolean readSnapshot(UA_Client *client, struct Snapshot *snap) {
    UA_Boolean ok = UA_TRUE;
    ok = readStringNode(client, "Hostname", snap->hostname, sizeof(snap->hostname)) && ok;
    ok = readStringNode(client, "OSRelease", snap->osRelease, sizeof(snap->osRelease)) && ok;
    ok = readDoubleNode(client, "MonotonicSeconds", &snap->monotonicSeconds) && ok;
    ok = readInt32Node(client, "OnlineCPUs", &snap->onlineCpus) && ok;
    ok = readUInt64Node(client, "FreeDiskBytes", &snap->freeDiskBytes) && ok;
    return ok;
}

static void render(const struct Snapshot *snap, unsigned long refresh) {
    /* Uptime from the monotonic clock: HH:MM:SS (hours may exceed 24) */
    unsigned long long totalSec = (unsigned long long)snap->monotonicSeconds;
    unsigned long long hours = totalSec / 3600;
    unsigned int minutes = (unsigned int)((totalSec % 3600) / 60);
    unsigned int seconds = (unsigned int)(totalSec % 60);

    double freeMiB = (double)snap->freeDiskBytes / (1024.0 * 1024.0);
    int filled = (int)(freeMiB / DISK_BAR_FULL_MIB * DISK_BAR_WIDTH);
    if(filled < 0)
        filled = 0;
    if(filled > DISK_BAR_WIDTH)
        filled = DISK_BAR_WIDTH;
    char bar[DISK_BAR_WIDTH + 1];
    for(int i = 0; i < DISK_BAR_WIDTH; i++)
        bar[i] = i < filled ? '#' : '-';
    bar[DISK_BAR_WIDTH] = '\0';

    /* Cursor home + clear: redraw the screen in place */
    printf("\033[H\033[2J");
    printf("================================================================\n");
    printf("  QNX SYSTEM MONITOR   live OPC UA telemetry   refresh #%lu\n",
           refresh);
    printf("================================================================\n");
    printf("  Hostname          : %s\n", snap->hostname);
    printf("  OS release        : %s\n", snap->osRelease);
    printf("  Uptime            : %02llu:%02u:%02u  (monotonic %.1f s)\n",
           hours, minutes, seconds, snap->monotonicSeconds);
    printf("  Online CPUs       : %d\n", snap->onlineCpus);
    printf("  Free disk (/data) : %6.1f MiB  [%s]\n", freeMiB, bar);
    printf("================================================================\n");
    printf("  Server: opc.tcp://localhost:4840 - updates every 1 s - Ctrl-C to exit\n");
    fflush(stdout);
}

int main(int argc, char **argv) {
    unsigned long maxRefresh = 0; /* 0 = run until Ctrl-C */
    if(argc > 1)
        maxRefresh = strtoul(argv[1], NULL, 10);

    signal(SIGINT, onSigint);
    signal(SIGTERM, onSigint);

    UA_Client *client = UA_Client_new();
    UA_ClientConfig_setDefault(UA_Client_getConfig(client));

    UA_StatusCode rc = UA_Client_connect(client, "opc.tcp://localhost:4840");
    if(rc != UA_STATUSCODE_GOOD) {
        printf("Could not connect: %s\n", UA_StatusCode_name(rc));
        UA_Client_delete(client);
        return 1;
    }

    printf("\033[?25l"); /* hide cursor while monitoring */
    unsigned long refresh = 0;
    while(running) {
        struct Snapshot snap;
        memset(&snap, 0, sizeof(snap));
        if(!readSnapshot(client, &snap))
            break;
        refresh++;
        render(&snap, refresh);
        if(maxRefresh > 0 && refresh >= maxRefresh)
            break;
        /* Sleep 1 s in short slices so Ctrl-C reacts promptly */
        for(int i = 0; i < 10 && running; i++)
            usleep(100 * 1000);
    }
    printf("\033[?25h"); /* show cursor again */
    printf("\nMonitor stopped after %lu refreshes.\n", refresh);

    UA_Client_disconnect(client);
    UA_Client_delete(client);
    return 0;
}
