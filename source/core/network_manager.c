/*
 * Soul Android Emulator - Network Manager
 * Virtual networking, VPN, proxy support
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "soul_android.h"

#ifdef _WIN32
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#endif

// Network context per instance
typedef struct {
    int instance_id;
    NetworkMode mode;
    bool connected;
    char ip_address[32];
    char gateway[32];
    char dns_primary[32];
    char dns_secondary[32];
    
    // Proxy settings
    bool proxy_enabled;
    char proxy_host[256];
    int proxy_port;
    
    // VPN settings
    bool vpn_enabled;
    char vpn_config_path[1024];
    
    // Speed throttling
    int download_limit_kbps;
    int upload_limit_kbps;
    
    // Statistics
    uint64_t rx_bytes;
    uint64_t tx_bytes;
    uint64_t rx_packets;
    uint64_t tx_packets;
} NetworkContext;

static NetworkContext g_network[MAX_INSTANCES];
static bool g_network_initialized = false;

// Initialize network subsystem
int network_init(void) {
    if (g_network_initialized) return 0;
    
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return -1;
    }
#endif
    
    memset(g_network, 0, sizeof(g_network));
    g_network_initialized = true;
    
    printf("[Network] Network subsystem initialized\n");
    return 0;
}

// Shutdown network subsystem
void network_shutdown(void) {
    if (!g_network_initialized) return;
    
#ifdef _WIN32
    WSACleanup();
#endif
    
    g_network_initialized = false;
}

// Create network context for instance
int network_create_context(int instance_id, NetworkMode mode) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    NetworkContext* ctx = &g_network[instance_id];
    memset(ctx, 0, sizeof(NetworkContext));
    ctx->instance_id = instance_id;
    ctx->mode = mode;
    ctx->download_limit_kbps = 0; // No limit
    ctx->upload_limit_kbps = 0;   // No limit
    
    // Generate virtual IP
    snprintf(ctx->ip_address, sizeof(ctx->ip_address), "192.168.%d.%d",
             100 + (instance_id / 256), 2 + (instance_id % 256));
    snprintf(ctx->gateway, sizeof(ctx->gateway), "192.168.%d.1",
             100 + (instance_id / 256));
    strcpy(ctx->dns_primary, "8.8.8.8");
    strcpy(ctx->dns_secondary, "8.8.4.4");
    
    ctx->connected = true;
    
    printf("[Network] Created network context for instance %d (IP: %s)\n",
           instance_id, ctx->ip_address);
    return 0;
}

// Destroy network context
int network_destroy_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    memset(&g_network[instance_id], 0, sizeof(NetworkContext));
    printf("[Network] Destroyed network context for instance %d\n", instance_id);
    return 0;
}

// Set network mode
SOUL_API int soul_set_network_mode(int instance_id, NetworkMode mode) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    g_network[instance_id].mode = mode;
    
    const char* mode_names[] = {"NAT", "Bridge", "Host-Only", "None"};
    printf("[Network] Set network mode for instance %d: %s\n",
           instance_id, mode_names[mode]);
    return 0;
}

// Set network speed limits
SOUL_API int soul_set_network_speed(int instance_id, int download_kbps, int upload_kbps) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    g_network[instance_id].download_limit_kbps = download_kbps;
    g_network[instance_id].upload_limit_kbps = upload_kbps;
    
    printf("[Network] Set speed limits for instance %d: %d/%d Kbps\n",
           instance_id, download_kbps, upload_kbps);
    return 0;
}

// Set proxy
SOUL_API int soul_set_proxy(int instance_id, const char* host, int port) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    NetworkContext* ctx = &g_network[instance_id];
    
    if (host && port > 0) {
        strncpy(ctx->proxy_host, host, sizeof(ctx->proxy_host) - 1);
        ctx->proxy_port = port;
        ctx->proxy_enabled = true;
        printf("[Network] Enabled proxy for instance %d: %s:%d\n",
               instance_id, host, port);
    } else {
        ctx->proxy_enabled = false;
        printf("[Network] Disabled proxy for instance %d\n", instance_id);
    }
    
    return 0;
}

// Enable VPN
SOUL_API int soul_enable_vpn(int instance_id, const char* config_path) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    NetworkContext* ctx = &g_network[instance_id];
    
    if (config_path) {
        strncpy(ctx->vpn_config_path, config_path, sizeof(ctx->vpn_config_path) - 1);
        ctx->vpn_enabled = true;
        printf("[Network] Enabled VPN for instance %d: %s\n",
               instance_id, config_path);
    } else {
        ctx->vpn_enabled = false;
        printf("[Network] Disabled VPN for instance %d\n", instance_id);
    }
    
    return 0;
}

// Get network stats
void network_get_stats(int instance_id, uint64_t* rx_bytes, uint64_t* tx_bytes) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return;
    
    NetworkContext* ctx = &g_network[instance_id];
    if (rx_bytes) *rx_bytes = ctx->rx_bytes;
    if (tx_bytes) *tx_bytes = ctx->tx_bytes;
}

// Get IP address
const char* network_get_ip(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return NULL;
    return g_network[instance_id].ip_address;
}
