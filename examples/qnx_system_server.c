/* QNX system information exposed as OPC UA nodes.
 *
 * Part of the open62541 QNX 8.0 port demo: a small OPC UA server that
 * publishes live QNX system variables (hostname, OS release, monotonic
 * clock, online CPUs, free disk space) as variable nodes. A repeated
 * server callback refreshes the values once per second, so client
 * Reads always see current data from the QNX microkernel.
 *
 * Implementation note: all values are published with
 * UA_Variant_setScalarCopy(). The shallow UA_Variant_setScalar()
 * stores a pointer to the caller's variable; combining it with
 * UA_Variant_clear() (or with a data-source read, where the server
 * clears the returned value) frees a stack address and corrupts the
 * heap — a bug in this demo's first version, not in open62541.
 *
 * License: MPL-2.0 (same as open62541).
 */
#include <open62541/server.h>
#include <open62541/server_config_default.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <sys/statvfs.h>

/* ---- value getters: fill a Variant with an owned copy of the value ---- */

static void fillHostname(UA_Variant *v) {
    struct utsname u;
    uname(&u);
    UA_String val = UA_STRING_ALLOC(u.nodename);
    UA_Variant_setScalarCopy(v, &val, &UA_TYPES[UA_TYPES_STRING]);
    UA_String_clear(&val);
}

static void fillRelease(UA_Variant *v) {
    struct utsname u;
    uname(&u);
    char buf[128];
    snprintf(buf, sizeof(buf), "%s %s (%s)", u.sysname, u.release, u.machine);
    UA_String val = UA_STRING_ALLOC(buf);
    UA_Variant_setScalarCopy(v, &val, &UA_TYPES[UA_TYPES_STRING]);
    UA_String_clear(&val);
}

static void fillMonotonic(UA_Variant *v) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    UA_Double val = (UA_Double)ts.tv_sec + (UA_Double)ts.tv_nsec / 1e9;
    UA_Variant_setScalarCopy(v, &val, &UA_TYPES[UA_TYPES_DOUBLE]);
}

static void fillCpuCount(UA_Variant *v) {
    UA_Int32 val = (UA_Int32)sysconf(_SC_NPROCESSORS_ONLN);
    UA_Variant_setScalarCopy(v, &val, &UA_TYPES[UA_TYPES_INT32]);
}

static void fillFreeDisk(UA_Variant *v) {
    /* sysconf(_SC_PHYS_PAGES) / (_SC_AVPHYS_PAGES) both return -1 on
     * QNX, so memory size is not published; free disk space via
     * statvfs() is the portable live value instead. */
    struct statvfs sv;
    UA_UInt64 val = 0;
    if(statvfs("/data", &sv) == 0)
        val = (UA_UInt64)sv.f_bfree * (UA_UInt64)sv.f_frsize;
    UA_Variant_setScalarCopy(v, &val, &UA_TYPES[UA_TYPES_UINT64]);
}

typedef void (*FillFn)(UA_Variant *);

struct LiveNode {
    const char *name;
    FillFn fill;
    const UA_DataType *type;
};

static const struct LiveNode liveNodes[] = {
    {"Hostname", fillHostname, &UA_TYPES[UA_TYPES_STRING]},
    {"OSRelease", fillRelease, &UA_TYPES[UA_TYPES_STRING]},
    {"MonotonicSeconds", fillMonotonic, &UA_TYPES[UA_TYPES_DOUBLE]},
    {"OnlineCPUs", fillCpuCount, &UA_TYPES[UA_TYPES_INT32]},
    {"FreeDiskBytes", fillFreeDisk, &UA_TYPES[UA_TYPES_UINT64]},
};

#define LIVE_NODE_COUNT (sizeof(liveNodes) / sizeof(liveNodes[0]))

static void refreshNode(UA_Server *server, const struct LiveNode *node) {
    UA_Variant value;
    UA_Variant_init(&value);
    node->fill(&value);
    UA_Server_writeValue(server, UA_NODEID_STRING(1, (char *)(uintptr_t)node->name),
                         value);
    UA_Variant_clear(&value);
}

static void refreshAll(UA_Server *server, void *data) {
    (void)data;
    for(size_t i = 0; i < LIVE_NODE_COUNT; i++)
        refreshNode(server, &liveNodes[i]);
}

int main(void) {
    UA_Server *server = UA_Server_new();
    UA_ServerConfig_setDefault(UA_Server_getConfig(server));

    for(size_t i = 0; i < LIVE_NODE_COUNT; i++) {
        const struct LiveNode *node = &liveNodes[i];
        UA_VariableAttributes attr = UA_VariableAttributes_default;
        node->fill(&attr.value);
        attr.description = UA_LOCALIZEDTEXT("en-US", (char *)(uintptr_t)node->name);
        attr.displayName = UA_LOCALIZEDTEXT("en-US", (char *)(uintptr_t)node->name);
        attr.dataType = node->type->typeId;
        attr.accessLevel = UA_ACCESSLEVELMASK_READ;
        UA_StatusCode rc = UA_Server_addVariableNode(
            server, UA_NODEID_STRING(1, (char *)(uintptr_t)node->name),
            UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER),
            UA_NODEID_NUMERIC(0, UA_NS0ID_ORGANIZES),
            UA_QUALIFIEDNAME(1, (char *)(uintptr_t)node->name),
            UA_NODEID_NUMERIC(0, UA_NS0ID_BASEDATAVARIABLETYPE),
            attr, NULL, NULL);
        UA_Variant_clear(&attr.value);
        if(rc != UA_STATUSCODE_GOOD)
            printf("addVariableNode(%s) failed: %s\n",
                   node->name, UA_StatusCode_name(rc));
    }

    /* Refresh the published values once per second */
    UA_Server_addRepeatedCallback(server, refreshAll, NULL, 1000.0, NULL);

    printf("QNX system OPC UA server listening on opc.tcp://0.0.0.0:4840\n");
    fflush(stdout);
    UA_Boolean running = true;
    UA_StatusCode rc = UA_Server_run(server, &running);
    UA_Server_delete(server);
    return (int)rc;
}
