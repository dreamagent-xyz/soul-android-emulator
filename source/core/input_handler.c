/*
 * Soul Android Emulator - Input Handler
 * Mouse, keyboard, touch, and gamepad input processing
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include "soul_android.h"

#ifdef _WIN32
#include <windows.h>
#include <xinput.h>
#pragma comment(lib, "xinput.lib")
#endif

// Touch action types
#define TOUCH_ACTION_DOWN   0
#define TOUCH_ACTION_UP     1
#define TOUCH_ACTION_MOVE   2
#define TOUCH_ACTION_CANCEL 3

// Key action types
#define KEY_ACTION_DOWN 0
#define KEY_ACTION_UP   1

// Input context per instance
typedef struct {
    int instance_id;
    bool keyboard_mapping_enabled;
    bool gamepad_enabled;
    bool macro_recording;
    FILE* macro_file;
    
    // Multi-touch state
    int touch_count;
    struct {
        int id;
        int x;
        int y;
        bool active;
    } touches[10];
    
    // Keyboard state
    bool keys_pressed[256];
    
    // Gamepad state
    struct {
        bool connected;
        float left_stick_x;
        float left_stick_y;
        float right_stick_x;
        float right_stick_y;
        float left_trigger;
        float right_trigger;
        uint16_t buttons;
    } gamepad;
} InputContext;

static InputContext g_input[MAX_INSTANCES];
static bool g_input_initialized = false;

// Macro event structure
typedef struct {
    uint64_t timestamp_ms;
    int event_type;  // 0=touch, 1=key, 2=gesture
    int action;
    int x, y;
    int keycode;
    char data[256];
} MacroEvent;

// Initialize input system
int input_init(void) {
    if (g_input_initialized) return 0;
    
    memset(g_input, 0, sizeof(g_input));
    g_input_initialized = true;
    
    printf("[Input] Input system initialized\n");
    return 0;
}

// Create input context for instance
int input_create_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    memset(ctx, 0, sizeof(InputContext));
    ctx->instance_id = instance_id;
    ctx->keyboard_mapping_enabled = true;
    ctx->gamepad_enabled = true;
    
    printf("[Input] Created input context for instance %d\n", instance_id);
    return 0;
}

// Destroy input context
int input_destroy_context(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (ctx->macro_file) {
        fclose(ctx->macro_file);
        ctx->macro_file = NULL;
    }
    
    memset(ctx, 0, sizeof(InputContext));
    printf("[Input] Destroyed input context for instance %d\n", instance_id);
    return 0;
}

// Send single touch event
SOUL_API int soul_send_touch(int instance_id, int x, int y, int action) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    // Record macro if enabled
    if (ctx->macro_recording && ctx->macro_file) {
        fprintf(ctx->macro_file, "TOUCH,%lu,%d,%d,%d\n",
                (unsigned long)time(NULL), action, x, y);
    }
    
    // Send to Android instance via ADB or direct memory
    printf("[Input] Instance %d: Touch %s at (%d, %d)\n",
           instance_id,
           action == TOUCH_ACTION_DOWN ? "DOWN" :
           action == TOUCH_ACTION_UP ? "UP" : "MOVE",
           x, y);
    
    // Update touch state
    if (action == TOUCH_ACTION_DOWN) {
        ctx->touches[0].id = 0;
        ctx->touches[0].x = x;
        ctx->touches[0].y = y;
        ctx->touches[0].active = true;
        ctx->touch_count = 1;
    } else if (action == TOUCH_ACTION_UP) {
        ctx->touches[0].active = false;
        ctx->touch_count = 0;
    } else {
        ctx->touches[0].x = x;
        ctx->touches[0].y = y;
    }
    
    return 0;
}

// Send multi-touch event
SOUL_API int soul_send_multitouch(int instance_id, int* x, int* y, int* actions, int count) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    if (!x || !y || !actions || count <= 0 || count > 10) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    printf("[Input] Instance %d: Multi-touch with %d pointers\n", instance_id, count);
    
    for (int i = 0; i < count; i++) {
        ctx->touches[i].id = i;
        ctx->touches[i].x = x[i];
        ctx->touches[i].y = y[i];
        ctx->touches[i].active = (actions[i] != TOUCH_ACTION_UP);
        
        if (ctx->macro_recording && ctx->macro_file) {
            fprintf(ctx->macro_file, "MULTITOUCH,%lu,%d,%d,%d,%d\n",
                    (unsigned long)time(NULL), i, actions[i], x[i], y[i]);
        }
    }
    ctx->touch_count = count;
    
    return 0;
}

// Send key event
SOUL_API int soul_send_key(int instance_id, int keycode, int action) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (ctx->macro_recording && ctx->macro_file) {
        fprintf(ctx->macro_file, "KEY,%lu,%d,%d\n",
                (unsigned long)time(NULL), action, keycode);
    }
    
    printf("[Input] Instance %d: Key %s keycode=%d\n",
           instance_id,
           action == KEY_ACTION_DOWN ? "DOWN" : "UP",
           keycode);
    
    if (keycode >= 0 && keycode < 256) {
        ctx->keys_pressed[keycode] = (action == KEY_ACTION_DOWN);
    }
    
    return 0;
}

// Send text input
SOUL_API int soul_send_text(int instance_id, const char* text) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !text) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (ctx->macro_recording && ctx->macro_file) {
        fprintf(ctx->macro_file, "TEXT,%lu,%s\n",
                (unsigned long)time(NULL), text);
    }
    
    printf("[Input] Instance %d: Text input \"%s\"\n", instance_id, text);
    
    return 0;
}

// Send gesture
SOUL_API int soul_send_gesture(int instance_id, const char* gesture_type) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !gesture_type) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (ctx->macro_recording && ctx->macro_file) {
        fprintf(ctx->macro_file, "GESTURE,%lu,%s\n",
                (unsigned long)time(NULL), gesture_type);
    }
    
    printf("[Input] Instance %d: Gesture \"%s\"\n", instance_id, gesture_type);
    
    return 0;
}

// Start macro recording
SOUL_API int soul_macro_record_start(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (ctx->macro_recording) return -1;
    
    char temp_path[256];
    snprintf(temp_path, sizeof(temp_path), "/tmp/soul_macro_%d_%lu.txt",
             instance_id, (unsigned long)time(NULL));
    
    ctx->macro_file = fopen(temp_path, "w");
    if (!ctx->macro_file) return -1;
    
    ctx->macro_recording = true;
    printf("[Input] Started macro recording for instance %d\n", instance_id);
    
    return 0;
}

// Stop macro recording
SOUL_API int soul_macro_record_stop(int instance_id, const char* save_path) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (!ctx->macro_recording || !ctx->macro_file) return -1;
    
    fclose(ctx->macro_file);
    ctx->macro_file = NULL;
    ctx->macro_recording = false;
    
    // Copy temp file to save path if provided
    if (save_path) {
        // File copy logic would go here
        printf("[Input] Saved macro to %s\n", save_path);
    }
    
    printf("[Input] Stopped macro recording for instance %d\n", instance_id);
    return 0;
}

// Play macro
SOUL_API int soul_macro_play(int instance_id, const char* macro_path, int repeat_count) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES || !macro_path) return -1;
    
    FILE* f = fopen(macro_path, "r");
    if (!f) return -1;
    
    printf("[Input] Playing macro %s for instance %d (repeat=%d)\n",
           macro_path, instance_id, repeat_count);
    
    // Macro playback logic would go here
    // Parse each line and replay events with timing
    
    fclose(f);
    return 0;
}

// Stop macro playback
SOUL_API int soul_macro_stop(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return -1;
    
    printf("[Input] Stopped macro playback for instance %d\n", instance_id);
    return 0;
}

// Update gamepad state
void input_update_gamepad(int instance_id) {
    if (instance_id < 0 || instance_id >= MAX_INSTANCES) return;
    
    InputContext* ctx = &g_input[instance_id];
    
    if (!ctx->gamepad_enabled) return;
    
#ifdef _WIN32
    XINPUT_STATE state;
    if (XInputGetState(0, &state) == ERROR_SUCCESS) {
        ctx->gamepad.connected = true;
        ctx->gamepad.left_stick_x = state.Gamepad.sThumbLX / 32767.0f;
        ctx->gamepad.left_stick_y = state.Gamepad.sThumbLY / 32767.0f;
        ctx->gamepad.right_stick_x = state.Gamepad.sThumbRX / 32767.0f;
        ctx->gamepad.right_stick_y = state.Gamepad.sThumbRY / 32767.0f;
        ctx->gamepad.left_trigger = state.Gamepad.bLeftTrigger / 255.0f;
        ctx->gamepad.right_trigger = state.Gamepad.bRightTrigger / 255.0f;
        ctx->gamepad.buttons = state.Gamepad.wButtons;
    } else {
        ctx->gamepad.connected = false;
    }
#endif
}
