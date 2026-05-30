/*
 * Soul Android Emulator - ADB Integration
 * Android Debug Bridge integration for development and control
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "soul_android.h"

#ifdef _WIN32
#include <windows.h>
#define popen _popen
#define pclose _pclose
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

// ADB context per instance
typedef struct {
    int instance_id;
    bool connected;
    int port;
    char device_serial[64];
    bool wireless_enabled;
    char wireless_ip[32];
} ADBContext;

static ADBContext g_adb[MAX_INSTANCES];
static bool g_adb_initialized = false;
static char g_adb_path[1024] = "adb";

// Initialize ADB system
int adb_init(void) {
    if (g_adb_initialized) return 0;
    
    memset(g_adb, 0, sizeof(g_adb));
    
    // Try to find ADB
#ifdef _WIN32
    const char* paths[] = {
        "adb.exe",
        "C:\\platform-tools\\adb.exe",
        "C:\\Android\\platform-tools\\adb.exe",
        NULL
    };
#else
    const char* paths[] = {
        "adb",
        "/usr/bin/adb",
        "/usr/local/bin/adb",
        "/opt/android-sdk/platform-tools/adb",
        NULL
    };
#endif
    
    for (int i = 0; paths[i]; i++) {
        char cmd[1024];
#ifdef _WIN32
        snprintf(cmd, sizeof(cmd), "%s version > NUL 2>&1", paths[i]);
#else
        snprintf(cmd, sizeof(cmd), "%s version > /dev/null 2>&1", paths[i]);
#endif
        if (system(cmd) == 0) {
            strncpy(g_adb_path, paths[i], sizeof(g_adb_path) - 1);
            break;
        }
    }
    
    g_adb_initialized = true;
    printf("[ADB] ADB integration initialized (using: %s)\n", g_adb_path);
    return 0;
}

// Create ADB context for instance
int adb_create_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    ADBContext* ctx = &g_adb[instance_id];
    memset(ctx, 0, sizeof(ADBContext));
    ctx->instance_id = instance_id;
    ctx->port = 5555 + (instance_id * 2);
    snprintf(ctx->device_serial, sizeof(ctx->device_serial),
             "localhost:%d", ctx->port);
    
    printf("[ADB] Created ADB context for instance %d (port: %d)\n",
           instance_id, ctx->port);
    return 0;
}

// Destroy ADB context
int adb_destroy_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    if (g_adb[instance_id].connected) {
        // Disconnect
        char cmd[512];
        snprintf(cmd, sizeof(cmd), "%s disconnect %s",
                 g_adb_path, g_adb[instance_id].device_serial);
        (void)system(cmd);  // Ignore return value intentionally
    }
    
    memset(&g_adb[instance_id], 0, sizeof(ADBContext));
    printf("[ADB] Destroyed ADB context for instance %d\n", instance_id);
    return 0;
}

// Connect to instance via ADB
SOUL_API int soul_adb_connect(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    ADBContext* ctx = &g_adb[instance_id];
    
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "%s connect %s", g_adb_path, ctx->device_serial);
    
    printf("[ADB] Connecting to instance %d: %s\n", instance_id, ctx->device_serial);
    
    int ret = system(cmd);
    ctx->connected = (ret == 0);
    
    if (ctx->connected) {
        printf("[ADB] Connected to instance %d\n", instance_id);
    } else {
        printf("[ADB] Failed to connect to instance %d\n", instance_id);
    }
    
    return ctx->connected ? 0 : -1;
}

// Execute ADB command
SOUL_API int soul_adb_command(int instance_id, const char* command, char* output, int max_len) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !command) return -1;
    
    ADBContext* ctx = &g_adb[instance_id];
    
    char full_cmd[2048];
    snprintf(full_cmd, sizeof(full_cmd), "%s -s %s %s",
             g_adb_path, ctx->device_serial, command);
    
    printf("[ADB] Executing on instance %d: %s\n", instance_id, command);
    
    FILE* pipe = popen(full_cmd, "r");
    if (!pipe) return -1;
    
    if (output && max_len > 0) {
        size_t total = 0;
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), pipe) && total < (size_t)(max_len - 1)) {
            size_t len = strlen(buffer);
            if (total + len < (size_t)(max_len - 1)) {
                memcpy(output + total, buffer, len);
                total += len;
            }
        }
        output[total] = '\0';
    }
    
    int status = pclose(pipe);
#ifdef _WIN32
    return status == 0 ? 0 : -1;
#else
    return WEXITSTATUS(status) == 0 ? 0 : -1;
#endif
}

// Get ADB port for instance
SOUL_API int soul_get_adb_port(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    return g_adb[instance_id].port;
}

// List connected devices
int adb_list_devices(char* output, int max_len) {
    if (!output || max_len <= 0) return -1;
    
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "%s devices -l", g_adb_path);
    
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return -1;
    
    size_t total = 0;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) && total < (size_t)(max_len - 1)) {
        size_t len = strlen(buffer);
        if (total + len < (size_t)(max_len - 1)) {
            memcpy(output + total, buffer, len);
            total += len;
        }
    }
    output[total] = '\0';
    
    pclose(pipe);
    return 0;
}

// Get device properties
int adb_get_prop(int instance_id, const char* prop, char* value, int max_len) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    if (!prop || !value || max_len <= 0) return -1;
    
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "shell getprop %s", prop);
    
    return soul_adb_command(instance_id, cmd, value, max_len);
}

// Logcat streaming
int adb_start_logcat(int instance_id, const char* filter, FILE** stream) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    ADBContext* ctx = &g_adb[instance_id];
    
    char cmd[1024];
    if (filter && strlen(filter) > 0) {
        snprintf(cmd, sizeof(cmd), "%s -s %s logcat %s",
                 g_adb_path, ctx->device_serial, filter);
    } else {
        snprintf(cmd, sizeof(cmd), "%s -s %s logcat",
                 g_adb_path, ctx->device_serial);
    }
    
    *stream = popen(cmd, "r");
    return *stream ? 0 : -1;
}
