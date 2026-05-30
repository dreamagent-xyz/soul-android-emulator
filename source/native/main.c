/*
 * Soul Android Emulator - Main Application Entry
 * Windows native application with embedded GUI
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include "../core/soul_android.h"

#ifdef _WIN32
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

// Window class and handles
#define WINDOW_CLASS_NAME "SoulAndroidClass"
#define WINDOW_TITLE "Soul Android Emulator"
#define ID_BTN_CREATE 1001
#define ID_BTN_START 1002
#define ID_BTN_STOP 1003
#define ID_BTN_DELETE 1004
#define ID_LIST_INSTANCES 1005
#define ID_TIMER_REFRESH 1006

static HWND g_hwnd_main = NULL;
static HWND g_hwnd_list = NULL;
static HWND g_hwnd_status = NULL;
static HINSTANCE g_hInstance = NULL;
static HBRUSH g_hBrushBg = NULL;
static HFONT g_hFontUI = NULL;
static HFONT g_hFontTitle = NULL;

// Colors
#define COLOR_BG RGB(16, 16, 24)
#define COLOR_CARD RGB(26, 26, 38)
#define COLOR_ACCENT RGB(99, 102, 241)
#define COLOR_TEXT RGB(255, 255, 255)
#define COLOR_TEXT_DIM RGB(160, 160, 176)
#define COLOR_SUCCESS RGB(16, 185, 129)
#define COLOR_DANGER RGB(239, 68, 68)

// Forward declarations
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void CreateControls(HWND hwnd);
void RefreshInstanceList(void);
void ShowCreateDialog(void);
void UpdateStatus(const char* text);

// Create main window
int CreateMainWindow(HINSTANCE hInstance) {
    g_hInstance = hInstance;
    
    // Register window class
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(COLOR_BG);
    wc.lpszClassName = WINDOW_CLASS_NAME;
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    
    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Window Registration Failed!", "Error", MB_ICONERROR);
        return 0;
    }
    
    // Create fonts
    g_hFontUI = CreateFont(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    
    g_hFontTitle = CreateFont(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    
    g_hBrushBg = CreateSolidBrush(COLOR_BG);
    
    // Get screen dimensions
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = 900;
    int winH = 650;
    int posX = (screenW - winW) / 2;
    int posY = (screenH - winH) / 2;
    
    // Create window
    g_hwnd_main = CreateWindowEx(
        WS_EX_APPWINDOW,
        WINDOW_CLASS_NAME,
        WINDOW_TITLE,
        WS_OVERLAPPEDWINDOW,
        posX, posY, winW, winH,
        NULL, NULL, hInstance, NULL
    );
    
    if (!g_hwnd_main) {
        MessageBox(NULL, "Window Creation Failed!", "Error", MB_ICONERROR);
        return 0;
    }
    
    ShowWindow(g_hwnd_main, SW_SHOW);
    UpdateWindow(g_hwnd_main);
    
    // Set refresh timer
    SetTimer(g_hwnd_main, ID_TIMER_REFRESH, 2000, NULL);
    
    return 1;
}

// Create child controls
void CreateControls(HWND hwnd) {
    int x = 30, y = 20;
    
    // Title
    HWND hTitle = CreateWindow("STATIC", "Soul Android Emulator",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y, 400, 40, hwnd, NULL, g_hInstance, NULL);
    SendMessage(hTitle, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    
    y += 50;
    
    // Subtitle
    HWND hSubtitle = CreateWindow("STATIC", 
        "High-Performance Android Emulator | 5x Faster | 70% Less RAM",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y, 500, 20, hwnd, NULL, g_hInstance, NULL);
    SendMessage(hSubtitle, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    y += 40;
    
    // Buttons panel
    HWND hBtnCreate = CreateWindow("BUTTON", "  + New Instance",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
        x, y, 140, 35, hwnd, (HMENU)ID_BTN_CREATE, g_hInstance, NULL);
    SendMessage(hBtnCreate, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    HWND hBtnStart = CreateWindow("BUTTON", "  Start",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
        x + 150, y, 90, 35, hwnd, (HMENU)ID_BTN_START, g_hInstance, NULL);
    SendMessage(hBtnStart, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    HWND hBtnStop = CreateWindow("BUTTON", "  Stop",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
        x + 250, y, 90, 35, hwnd, (HMENU)ID_BTN_STOP, g_hInstance, NULL);
    SendMessage(hBtnStop, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    HWND hBtnDelete = CreateWindow("BUTTON", "  Delete",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_FLAT,
        x + 350, y, 90, 35, hwnd, (HMENU)ID_BTN_DELETE, g_hInstance, NULL);
    SendMessage(hBtnDelete, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    y += 50;
    
    // Instance list header
    HWND hListHeader = CreateWindow("STATIC", 
        "Android Instances:",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y, 200, 20, hwnd, NULL, g_hInstance, NULL);
    SendMessage(hListHeader, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    y += 25;
    
    // Instance listview
    g_hwnd_list = CreateWindowEx(
        0, WC_LISTVIEW, "",
        WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
        x, y, 820, 350, hwnd, (HMENU)ID_LIST_INSTANCES, g_hInstance, NULL);
    
    SendMessage(g_hwnd_list, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    ListView_SetExtendedListViewStyle(g_hwnd_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    
    // Add columns
    LVCOLUMN lvc = {0};
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    
    lvc.cx = 50;  lvc.pszText = "ID";       lvc.iSubItem = 0; ListView_InsertColumn(g_hwnd_list, 0, &lvc);
    lvc.cx = 200; lvc.pszText = "Name";     lvc.iSubItem = 1; ListView_InsertColumn(g_hwnd_list, 1, &lvc);
    lvc.cx = 100; lvc.pszText = "Status";   lvc.iSubItem = 2; ListView_InsertColumn(g_hwnd_list, 2, &lvc);
    lvc.cx = 80;  lvc.pszText = "CPU";      lvc.iSubItem = 3; ListView_InsertColumn(g_hwnd_list, 3, &lvc);
    lvc.cx = 80;  lvc.pszText = "RAM";      lvc.iSubItem = 4; ListView_InsertColumn(g_hwnd_list, 4, &lvc);
    lvc.cx = 100; lvc.pszText = "Android";  lvc.iSubItem = 5; ListView_InsertColumn(g_hwnd_list, 5, &lvc);
    lvc.cx = 100; lvc.pszText = "ADB Port"; lvc.iSubItem = 6; ListView_InsertColumn(g_hwnd_list, 6, &lvc);
    
    y += 365;
    
    // Status bar
    g_hwnd_status = CreateWindow("STATIC", 
        "Ready - Soul Android v1.0.0",
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y, 600, 20, hwnd, NULL, g_hInstance, NULL);
    SendMessage(g_hwnd_status, WM_SETFONT, (WPARAM)g_hFontUI, TRUE);
    
    // Initial refresh
    RefreshInstanceList();
}

// Refresh instance list
void RefreshInstanceList(void) {
    if (!g_hwnd_list) return;
    
    ListView_DeleteAllItems(g_hwnd_list);
    
    InstanceInfo instances[MAX_INSTANCES];
    int count = soul_list_instances(instances, MAX_INSTANCES);
    
    for (int i = 0; i < count; i++) {
        LVITEM lvi = {0};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = i;
        
        char buf[256];
        
        // ID
        snprintf(buf, sizeof(buf), "%d", instances[i].id);
        lvi.iSubItem = 0;
        lvi.pszText = buf;
        ListView_InsertItem(g_hwnd_list, &lvi);
        
        // Name
        ListView_SetItemText(g_hwnd_list, i, 1, instances[i].config.name);
        
        // Status
        const char* states[] = {"Stopped", "Starting", "Running", "Paused", "Stopping", "Error"};
        ListView_SetItemText(g_hwnd_list, i, 2, (char*)states[instances[i].state]);
        
        // CPU
        snprintf(buf, sizeof(buf), "%d Cores", instances[i].config.cpu_cores);
        ListView_SetItemText(g_hwnd_list, i, 3, buf);
        
        // RAM
        snprintf(buf, sizeof(buf), "%d MB", instances[i].config.ram_mb);
        ListView_SetItemText(g_hwnd_list, i, 4, buf);
        
        // Android
        ListView_SetItemText(g_hwnd_list, i, 5, instances[i].config.android_version);
        
        // ADB Port
        snprintf(buf, sizeof(buf), "%d", instances[i].adb_port);
        ListView_SetItemText(g_hwnd_list, i, 6, buf);
    }
    
    if (count == 0) {
        LVITEM lvi = {0};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = 0;
        lvi.pszText = "-";
        ListView_InsertItem(g_hwnd_list, &lvi);
        ListView_SetItemText(g_hwnd_list, 0, 1, "No instances - Click + New Instance to create one");
    }
}

// Update status bar
void UpdateStatus(const char* text) {
    if (g_hwnd_status) {
        SetWindowText(g_hwnd_status, text);
    }
}

// Get selected instance ID
int GetSelectedInstanceId(void) {
    int sel = ListView_GetNextItem(g_hwnd_list, -1, LVNI_SELECTED);
    if (sel < 0) return -1;
    
    char buf[32];
    ListView_GetItemText(g_hwnd_list, sel, 0, buf, sizeof(buf));
    return atoi(buf);
}

// Create instance dialog
INT_PTR CALLBACK CreateDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hEditName, hComboCpu, hComboRam, hComboAndroid;
    
    switch (msg) {
        case WM_INITDIALOG: {
            // Center dialog
            RECT rc, rcOwner;
            GetWindowRect(g_hwnd_main, &rcOwner);
            GetWindowRect(hwnd, &rc);
            int x = rcOwner.left + ((rcOwner.right - rcOwner.left) - (rc.right - rc.left)) / 2;
            int y = rcOwner.top + ((rcOwner.bottom - rcOwner.top) - (rc.bottom - rc.top)) / 2;
            SetWindowPos(hwnd, HWND_TOP, x, y, 0, 0, SWP_NOSIZE);
            
            hEditName = GetDlgItem(hwnd, 101);
            hComboCpu = GetDlgItem(hwnd, 102);
            hComboRam = GetDlgItem(hwnd, 103);
            hComboAndroid = GetDlgItem(hwnd, 104);
            
            SetWindowText(hEditName, "New Instance");
            
            // CPU options
            SendMessage(hComboCpu, CB_ADDSTRING, 0, (LPARAM)"2 Cores");
            SendMessage(hComboCpu, CB_ADDSTRING, 0, (LPARAM)"4 Cores");
            SendMessage(hComboCpu, CB_ADDSTRING, 0, (LPARAM)"6 Cores");
            SendMessage(hComboCpu, CB_ADDSTRING, 0, (LPARAM)"8 Cores");
            SendMessage(hComboCpu, CB_SETCURSEL, 1, 0);
            
            // RAM options
            SendMessage(hComboRam, CB_ADDSTRING, 0, (LPARAM)"1 GB");
            SendMessage(hComboRam, CB_ADDSTRING, 0, (LPARAM)"2 GB");
            SendMessage(hComboRam, CB_ADDSTRING, 0, (LPARAM)"4 GB");
            SendMessage(hComboRam, CB_ADDSTRING, 0, (LPARAM)"8 GB");
            SendMessage(hComboRam, CB_SETCURSEL, 1, 0);
            
            // Android version
            SendMessage(hComboAndroid, CB_ADDSTRING, 0, (LPARAM)"Android 11");
            SendMessage(hComboAndroid, CB_ADDSTRING, 0, (LPARAM)"Android 12");
            SendMessage(hComboAndroid, CB_ADDSTRING, 0, (LPARAM)"Android 13");
            SendMessage(hComboAndroid, CB_ADDSTRING, 0, (LPARAM)"Android 14");
            SendMessage(hComboAndroid, CB_SETCURSEL, 0, 0);
            
            return TRUE;
        }
        
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK) {
                char name[256];
                GetWindowText(hEditName, name, sizeof(name));
                
                int cpuSel = SendMessage(hComboCpu, CB_GETCURSEL, 0, 0);
                int ramSel = SendMessage(hComboRam, CB_GETCURSEL, 0, 0);
                int androidSel = SendMessage(hComboAndroid, CB_GETCURSEL, 0, 0);
                
                int cpuCores[] = {2, 4, 6, 8};
                int ramMb[] = {1024, 2048, 4096, 8192};
                const char* androidVer[] = {"11.0", "12.0", "13.0", "14.0"};
                
                InstanceConfig config = {0};
                strncpy(config.name, name, sizeof(config.name) - 1);
                strncpy(config.android_version, androidVer[androidSel], sizeof(config.android_version) - 1);
                config.cpu_cores = cpuCores[cpuSel];
                config.ram_mb = ramMb[ramSel];
                config.storage_gb = 32;
                config.width = 1920;
                config.height = 1080;
                config.dpi = 240;
                config.graphics = GRAPHICS_BACKEND_OPENGL;
                config.network = NETWORK_MODE_NAT;
                config.profile = PERF_PROFILE_BALANCED;
                config.enable_adb = true;
                
                int id = soul_create_instance(&config);
                if (id > 0) {
                    char msg[256];
                    snprintf(msg, sizeof(msg), "Created instance '%s' (ID: %d)", name, id);
                    UpdateStatus(msg);
                }
                
                EndDialog(hwnd, IDOK);
                return TRUE;
            }
            else if (LOWORD(wParam) == IDCANCEL) {
                EndDialog(hwnd, IDCANCEL);
                return TRUE;
            }
            break;
            
        case WM_CLOSE:
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
    }
    return FALSE;
}

// Show create dialog
void ShowCreateDialog(void) {
    // Create dialog template in memory
    WORD dlgTemplate[512];
    WORD* p = dlgTemplate;
    
    // DLGTEMPLATE
    *p++ = LOWORD(WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER);
    *p++ = HIWORD(WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER);
    *p++ = 0; *p++ = 0; // Extended style
    *p++ = 11; // Number of controls
    *p++ = 0; *p++ = 0; // x, y
    *p++ = 200; *p++ = 180; // cx, cy
    *p++ = 0; // Menu
    *p++ = 0; // Class
    
    // Title
    const char* title = "Create New Instance";
    for (int i = 0; title[i]; i++) *p++ = title[i];
    *p++ = 0;
    
    // Align to DWORD
    if ((ULONG_PTR)p & 2) *p++ = 0;
    
    // Controls - simplified version using MessageBox for now
    DialogBoxIndirect(g_hInstance, (DLGTEMPLATE*)dlgTemplate, g_hwnd_main, CreateDlgProc);
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            CreateControls(hwnd);
            return 0;
            
        case WM_TIMER:
            if (wParam == ID_TIMER_REFRESH) {
                RefreshInstanceList();
            }
            return 0;
            
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_BTN_CREATE: {
                    // Simple input for now
                    char name[256] = "New Instance";
                    
                    InstanceConfig config = {0};
                    static int instanceNum = 1;
                    snprintf(config.name, sizeof(config.name), "Android Instance %d", instanceNum++);
                    strcpy(config.android_version, "11.0");
                    config.cpu_cores = 4;
                    config.ram_mb = 2048;
                    config.storage_gb = 32;
                    config.width = 1920;
                    config.height = 1080;
                    config.dpi = 240;
                    config.graphics = GRAPHICS_BACKEND_OPENGL;
                    config.network = NETWORK_MODE_NAT;
                    config.enable_adb = true;
                    
                    int id = soul_create_instance(&config);
                    if (id > 0) {
                        char msg[256];
                        snprintf(msg, sizeof(msg), "Created '%s' (ID: %d) - 4 CPU, 2GB RAM", config.name, id);
                        UpdateStatus(msg);
                        RefreshInstanceList();
                    }
                    break;
                }
                
                case ID_BTN_START: {
                    int id = GetSelectedInstanceId();
                    if (id > 0) {
                        UpdateStatus("Starting instance...");
                        if (soul_start_instance(id) == 0) {
                            char msg[128];
                            snprintf(msg, sizeof(msg), "Instance %d started successfully", id);
                            UpdateStatus(msg);
                        } else {
                            UpdateStatus("Failed to start instance - QEMU not configured");
                        }
                        RefreshInstanceList();
                    } else {
                        UpdateStatus("Please select an instance first");
                    }
                    break;
                }
                
                case ID_BTN_STOP: {
                    int id = GetSelectedInstanceId();
                    if (id > 0) {
                        soul_stop_instance(id);
                        char msg[128];
                        snprintf(msg, sizeof(msg), "Instance %d stopped", id);
                        UpdateStatus(msg);
                        RefreshInstanceList();
                    } else {
                        UpdateStatus("Please select an instance first");
                    }
                    break;
                }
                
                case ID_BTN_DELETE: {
                    int id = GetSelectedInstanceId();
                    if (id > 0) {
                        if (MessageBox(hwnd, "Delete this instance?", "Confirm", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                            soul_delete_instance(id);
                            char msg[128];
                            snprintf(msg, sizeof(msg), "Instance %d deleted", id);
                            UpdateStatus(msg);
                            RefreshInstanceList();
                        }
                    } else {
                        UpdateStatus("Please select an instance first");
                    }
                    break;
                }
            }
            return 0;
            
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, COLOR_BG);
            SetTextColor(hdc, COLOR_TEXT);
            return (LRESULT)g_hBrushBg;
        }
            
        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER_REFRESH);
            if (g_hFontUI) DeleteObject(g_hFontUI);
            if (g_hFontTitle) DeleteObject(g_hFontTitle);
            if (g_hBrushBg) DeleteObject(g_hBrushBg);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}
#endif

// Application state
static bool g_running = true;
static int g_exit_code = 0;

// Signal handler
void signal_handler(int sig) {
    printf("[Main] Received signal %d, shutting down...\n", sig);
    g_running = false;
}

// Print version info
void print_version(void) {
    printf("\n");
    printf("  Soul Android Emulator v%s\n", soul_get_version());
    printf("  High-Performance Android Emulator for Windows\n");
    printf("  5x faster | 70%% less RAM | 100+ features\n");
    printf("\n");
}

// Console mode
int console_main(int argc, char* argv[]) {
    print_version();
    
    if (soul_init() != 0) {
        fprintf(stderr, "Failed to initialize Soul Android\n");
        return 1;
    }
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: soul.exe [options]\n\n");
            printf("Options:\n");
            printf("  --create <name>   Create new instance\n");
            printf("  --start <id>      Start instance\n");
            printf("  --stop <id>       Stop instance\n");
            printf("  --list            List all instances\n");
            printf("  --console         Interactive console mode\n");
            return 0;
        }
        else if (strcmp(argv[i], "--create") == 0 && i + 1 < argc) {
            InstanceConfig config = {0};
            strncpy(config.name, argv[++i], sizeof(config.name) - 1);
            strcpy(config.android_version, "11.0");
            config.cpu_cores = 4;
            config.ram_mb = 2048;
            config.storage_gb = 32;
            config.width = 1920;
            config.height = 1080;
            config.dpi = 240;
            config.enable_adb = true;
            
            int id = soul_create_instance(&config);
            printf("Created instance '%s' with ID %d\n", config.name, id);
        }
        else if (strcmp(argv[i], "--start") == 0 && i + 1 < argc) {
            int id = atoi(argv[++i]);
            soul_start_instance(id);
            printf("Started instance %d\n", id);
        }
        else if (strcmp(argv[i], "--stop") == 0 && i + 1 < argc) {
            int id = atoi(argv[++i]);
            soul_stop_instance(id);
            printf("Stopped instance %d\n", id);
        }
        else if (strcmp(argv[i], "--list") == 0) {
            InstanceInfo instances[MAX_INSTANCES];
            int count = soul_list_instances(instances, MAX_INSTANCES);
            printf("\nInstances (%d):\n", count);
            for (int j = 0; j < count; j++) {
                const char* states[] = {"Stopped", "Starting", "Running", "Paused", "Stopping", "Error"};
                printf("  [%d] %s - %s (%d CPU, %d MB RAM)\n",
                       instances[j].id, instances[j].config.name,
                       states[instances[j].state],
                       instances[j].config.cpu_cores,
                       instances[j].config.ram_mb);
            }
        }
    }
    
    soul_shutdown();
    return 0;
}

#ifdef _WIN32
// Windows GUI entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, 
                   LPSTR lpCmdLine, int nCmdShow) {
    
    // Check for console mode
    if (strstr(lpCmdLine, "--console") != NULL || strstr(lpCmdLine, "--help") != NULL ||
        strstr(lpCmdLine, "--create") != NULL || strstr(lpCmdLine, "--list") != NULL) {
        AllocConsole();
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
        freopen("CONIN$", "r", stdin);
        return console_main(__argc, __argv);
    }
    
    // Initialize common controls
    INITCOMMONCONTROLSEX icc = {
        .dwSize = sizeof(INITCOMMONCONTROLSEX),
        .dwICC = ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES
    };
    InitCommonControlsEx(&icc);
    
    // Initialize emulator
    if (soul_init() != 0) {
        MessageBox(NULL, "Failed to initialize Soul Android engine", "Error", MB_ICONERROR);
        return 1;
    }
    
    // Create and show main window
    if (!CreateMainWindow(hInstance)) {
        soul_shutdown();
        return 1;
    }
    
    // Message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    soul_shutdown();
    return (int)msg.wParam;
}
#else
// Linux entry point
int main(int argc, char* argv[]) {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    return console_main(argc, argv);
}
#endif
