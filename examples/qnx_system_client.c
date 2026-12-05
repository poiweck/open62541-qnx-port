/* Client for the QNX system information demo server.
 *
 * Connects anonymously to opc.tcp://localhost:4840 and reads the QNX
 * system nodes twice, two seconds apart, so the live values
 * (monotonic clock, memory) visibly change between reads.
 *
 * License: MPL-2.0 (same as open62541).
 */
#include <open62541/client.h>
#include <open62541/client_config_default.h>
#include <open62541/client_highlevel.h>

#include <stdio.h>
#include <unistd.h>

static void readAll(UA_Client *client) {
    UA_Variant value;

    if(UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, "Hostname"), &value) == UA_STATUSCODE_GOOD &&
       UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_STRING])) {
        UA_String *s = (UA_String *)value.data;
        printf("Hostname            : %.*s\n", (int)s->length, s->data);
    }
    UA_Variant_clear(&value);

    if(UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, "OSRelease"), &value) == UA_STATUSCODE_GOOD &&
       UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_STRING])) {
        UA_String *s = (UA_String *)value.data;
        printf("OSRelease           : %.*s\n", (int)s->length, s->data);
    }
    UA_Variant_clear(&value);

    if(UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, "MonotonicSeconds"), &value) == UA_STATUSCODE_GOOD &&
       UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_DOUBLE])) {
        printf("MonotonicSeconds    : %.3f\n", *(UA_Double *)value.data);
    }
    UA_Variant_clear(&value);

    if(UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, "OnlineCPUs"), &value) == UA_STATUSCODE_GOOD &&
       UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_INT32])) {
        printf("OnlineCPUs          : %d\n", *(UA_Int32 *)value.data);
    }
    UA_Variant_clear(&value);

    if(UA_Client_readValueAttribute(client, UA_NODEID_STRING(1, "FreeDiskBytes"), &value) == UA_STATUSCODE_GOOD &&
       UA_Variant_hasScalarType(&value, &UA_TYPES[UA_TYPES_UINT64])) {
        printf("FreeDiskBytes       : %llu\n", (unsigned long long)*(UA_UInt64 *)value.data);
    }
    UA_Variant_clear(&value);
    fflush(stdout);
}

int main(void) {
    UA_Client *client = UA_Client_new();
    UA_ClientConfig_setDefault(UA_Client_getConfig(client));

    UA_StatusCode rc = UA_Client_connect(client, "opc.tcp://localhost:4840");
    if(rc != UA_STATUSCODE_GOOD) {
        printf("Could not connect: %s\n", UA_StatusCode_name(rc));
        UA_Client_delete(client);
        return 1;
    }
    printf("Connected to QNX system server.\n--- first read ---\n");
    readAll(client);
    sleep(2);
    printf("--- second read (2s later) ---\n");
    readAll(client);

    UA_Client_disconnect(client);
    UA_Client_delete(client);
    return 0;
}
