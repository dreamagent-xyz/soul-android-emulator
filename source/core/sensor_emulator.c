/*
 * Soul Android Emulator - Sensor Emulator
 * Emulates all Android hardware sensors
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <time.h>
#include "soul_android.h"

// Sensor context per instance
typedef struct {
    int instance_id;
    SensorData current;
    BatteryState battery;
    
    // Sensor enabled flags
    bool accelerometer_enabled;
    bool gyroscope_enabled;
    bool magnetometer_enabled;
    bool gps_enabled;
    bool light_enabled;
    bool proximity_enabled;
    bool pressure_enabled;
    bool humidity_enabled;
    bool temperature_enabled;
    bool step_counter_enabled;
} SensorContext;

static SensorContext g_sensors[MAX_INSTANCES];
static bool g_sensors_initialized = false;

// Initialize sensor system
int sensor_init(void) {
    if (g_sensors_initialized) return 0;
    
    memset(g_sensors, 0, sizeof(g_sensors));
    g_sensors_initialized = true;
    
    printf("[Sensor] Sensor emulation system initialized\n");
    return 0;
}

// Create sensor context for instance
int sensor_create_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    SensorContext* ctx = &g_sensors[instance_id];
    memset(ctx, 0, sizeof(SensorContext));
    ctx->instance_id = instance_id;
    
    // Enable all sensors by default
    ctx->accelerometer_enabled = true;
    ctx->gyroscope_enabled = true;
    ctx->magnetometer_enabled = true;
    ctx->gps_enabled = true;
    ctx->light_enabled = true;
    ctx->proximity_enabled = true;
    ctx->pressure_enabled = true;
    ctx->humidity_enabled = true;
    ctx->temperature_enabled = true;
    ctx->step_counter_enabled = true;
    
    // Set default values
    ctx->current.accelerometer[0] = 0.0f;
    ctx->current.accelerometer[1] = 0.0f;
    ctx->current.accelerometer[2] = 9.8f;  // Gravity
    
    ctx->current.gyroscope[0] = 0.0f;
    ctx->current.gyroscope[1] = 0.0f;
    ctx->current.gyroscope[2] = 0.0f;
    
    ctx->current.magnetometer[0] = 25.0f;
    ctx->current.magnetometer[1] = 0.0f;
    ctx->current.magnetometer[2] = -45.0f;
    
    ctx->current.latitude = 37.7749;   // San Francisco
    ctx->current.longitude = -122.4194;
    ctx->current.altitude = 16.0;
    
    ctx->current.light_level = 500.0f;  // Indoor lighting
    ctx->current.proximity = 5.0f;       // cm
    ctx->current.pressure = 1013.25f;   // Standard atmospheric
    ctx->current.humidity = 50.0f;      // %
    ctx->current.temperature = 22.0f;   // Celsius
    ctx->current.step_count = 0;
    
    // Battery defaults
    ctx->battery.level = 100;
    ctx->battery.is_charging = true;
    ctx->battery.temperature = 25;
    ctx->battery.voltage = 4200;
    strcpy(ctx->battery.health, "good");
    
    printf("[Sensor] Created sensor context for instance %d\n", instance_id);
    return 0;
}

// Destroy sensor context
int sensor_destroy_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    memset(&g_sensors[instance_id], 0, sizeof(SensorContext));
    printf("[Sensor] Destroyed sensor context for instance %d\n", instance_id);
    return 0;
}

// Set all sensor data
SOUL_API int soul_set_sensor_data(int instance_id, const SensorData* data) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !data) return -1;
    
    memcpy(&g_sensors[instance_id].current, data, sizeof(SensorData));
    printf("[Sensor] Updated sensor data for instance %d\n", instance_id);
    return 0;
}

// Set GPS location
SOUL_API int soul_set_location(int instance_id, double lat, double lon, double alt) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    SensorContext* ctx = &g_sensors[instance_id];
    ctx->current.latitude = lat;
    ctx->current.longitude = lon;
    ctx->current.altitude = alt;
    
    printf("[Sensor] Set location for instance %d: %.6f, %.6f, %.1fm\n",
           instance_id, lat, lon, alt);
    return 0;
}

// Set battery state
SOUL_API int soul_set_battery(int instance_id, const BatteryState* state) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !state) return -1;
    
    memcpy(&g_sensors[instance_id].battery, state, sizeof(BatteryState));
    
    printf("[Sensor] Set battery for instance %d: %d%% %s\n",
           instance_id, state->level,
           state->is_charging ? "(charging)" : "(discharging)");
    return 0;
}

// Get current sensor data
int sensor_get_data(int instance_id, SensorData* data) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !data) return -1;
    
    memcpy(data, &g_sensors[instance_id].current, sizeof(SensorData));
    return 0;
}

// Get battery state
int sensor_get_battery(int instance_id, BatteryState* state) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !state) return -1;
    
    memcpy(state, &g_sensors[instance_id].battery, sizeof(BatteryState));
    return 0;
}

// Simulate accelerometer shake
void sensor_simulate_shake(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return;
    
    SensorContext* ctx = &g_sensors[instance_id];
    
    // Random shake values
    ctx->current.accelerometer[0] = ((float)rand() / RAND_MAX) * 20.0f - 10.0f;
    ctx->current.accelerometer[1] = ((float)rand() / RAND_MAX) * 20.0f - 10.0f;
    ctx->current.accelerometer[2] = 9.8f + ((float)rand() / RAND_MAX) * 10.0f - 5.0f;
    
    printf("[Sensor] Simulated shake for instance %d\n", instance_id);
}

// Simulate rotation
void sensor_simulate_rotation(int instance_id, float yaw, float pitch, float roll) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return;
    
    SensorContext* ctx = &g_sensors[instance_id];
    
    ctx->current.gyroscope[0] = pitch;
    ctx->current.gyroscope[1] = yaw;
    ctx->current.gyroscope[2] = roll;
    
    // Update accelerometer based on rotation
    float rad_pitch = pitch * M_PI / 180.0f;
    float rad_roll = roll * M_PI / 180.0f;
    
    ctx->current.accelerometer[0] = 9.8f * sinf(rad_roll);
    ctx->current.accelerometer[1] = -9.8f * sinf(rad_pitch);
    ctx->current.accelerometer[2] = 9.8f * cosf(rad_pitch) * cosf(rad_roll);
    
    printf("[Sensor] Simulated rotation for instance %d: yaw=%.1f pitch=%.1f roll=%.1f\n",
           instance_id, yaw, pitch, roll);
}

// Increment step counter
void sensor_add_steps(int instance_id, int steps) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return;
    
    g_sensors[instance_id].current.step_count += steps;
    printf("[Sensor] Added %d steps for instance %d (total: %d)\n",
           steps, instance_id, g_sensors[instance_id].current.step_count);
}
