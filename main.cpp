#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <cmath>
#include <map>
#include <algorithm>
#include <thread>
#include <chrono>
#include <cstdlib>   // cho abs

#pragma comment(lib, "comctl32.lib")

// ===== CONSTANTS =====
#define BTN_MIN_SIZE 20
#define BTN_MAX_SIZE 50
#define WASD_SIZE 80
#define MAX_BUTTONS 200

#define ID_ADD_KEY 101
#define ID_ADD_WASD 102
#define ID_ADD_LMB 103
#define ID_ADD_RMB 104
#define ID_ADD_WHEELUP 105
#define ID_ADD_WHEELDOWN 106
#define ID_SAVE 107
#define ID_LOAD 108
#define ID_START 109
#define ID_MODE_NORMAL 110
#define ID_MODE_FPS 111
#define ID_TXT_KEY 112
#define ID_DLG_KEY 113
#define ID_LOCK 114
#define ID_UNLOCK 115
#define ID_OPACITY 116
#define ID_RESIZE 117
#define ID_COLOR 118
#define ID_PROFILE 119
#define ID_CALIB 120
#define ID_SENSITIVITY 121
#define ID_DEADZONE 122
#define ID_WALK_DIST 123
#define ID_RUN_DIST 124
#define ID_FPS_TOGGLE 125
#define ID_DELETE 126
#define ID_DUPLICATE 127
#define ID_RENAME 128
#define ID_HOLD 129
#define ID_DOUBLE_CLICK 130
#define ID_LONG_PRESS 131
#define ID_MACRO 132
#define ID_COOLDOWN 133
#define ID_GRID 134
#define ID_SNAP 135
#define ID_GUIDE 136
#define ID_ZOOM 137
#define ID_BACKUP 138
#define ID_EXPORT 139
#define ID_IMPORT 140
#define ID_TEST_TOUCH 141
#define ID_TEST_SWIPE 142
#define ID_ANALOG 143
#define ID_SPRINT_DELAY 144
#define ID_AUTO_RUN 145
#define ID_SMOOTHING 146
#define ID_ACCELERATION 147
#define ID_MAX_SWIPE 148
#define ID_POLLING 149
#define ID_ORIGIN_MARKER 150
#define ID_ORIGIN_POS 151
#define ID_SWIPE_LENGTH 152
#define ID_SWIPE_TIME 153
#define ID_RESET_TIME 154
#define ID_DEBUG_CAM 155
#define ID_ROTATION_LIMIT 156
#define ID_MOTION_SMOOTH 157
#define ID_MIDDLE_MOUSE 158
#define ID_MOUSE4 159
#define ID_MOUSE5 160
#define ID_SCROLL_HOLD 161
#define ID_CONT_SCROLL 162
#define ID_HOTKEY_SET 163
#define ID_HOTKEY_RESET 164
#define ID_HOTKEY_DISABLE 165
#define ID_PROFILE_RENAME 166
#define ID_PROFILE_DELETE 167
#define ID_PROFILE_DUP 168
#define ID_AUTO_SAVE 169
#define ID_AUTO_LOAD 170
#define ID_DARK_MODE 171
#define ID_LIGHT_MODE 172
#define ID_ICON 173
#define ID_STATUS_BAR 174
#define ID_FPS_STATUS 175
#define ID_OVERLAY_STATUS 176
#define ID_ADB_STATUS 177
#define ID_DEVICE_STATUS 178
#define ID_STARTUP 179
#define ID_TRAY 180
#define ID_UPDATE 181
#define ID_BACKUP_RESTORE 182
#define ID_JSON_EXPAND 183

struct Button {
    HWND hwnd;
    char label[32];
    char originalLabel[32];
    int x, y;
    int size;
    COLORREF color;
    int opacity;
    bool dragging;
    int offX, offY;
    bool isWASD;
    int wasdType;
    bool isMouse;
    bool isWheel;
    int wheelDir;
    bool hold;
    bool doubleClick;
    bool longPress;
    int longPressTime;
    std::vector<std::string> macro;
    int macroDelay;
    int cooldown;
    int holdTime;
    int clickCount;
    bool selected;
};

struct Profile {
    std::string name;
    std::string resolution;
    int opacity;
    float sensitivityX, sensitivityY;
    int deadZone;
    int walkDist, runDist;
    int sprintDelay;
    bool autoRun;
    float smoothing;
    float acceleration;
    int maxSwipe;
    int pollingRate;
    bool originMarker;
    POINT originPos;
    int swipeLength;
    int swipeTime;
    int resetTime;
    bool debugCam;
    int rotationLimit;
    bool motionSmooth;
    std::vector<Button> buttons;
    std::map<std::string, std::string> hotkeys;
};

std::vector<Button> g_buttons;
std::vector<Button> g_selected;
std::map<std::string, Profile> g_profiles;
std::string g_currentProfile = "default";
HWND g_main = NULL;
HWND g_startDlg = NULL;
bool g_fpsMode = false;
bool g_running = false;
bool g_cursorLocked = false;
bool g_layoutLocked = false;
bool g_overlayVisible = true;
bool g_showGrid = false;
bool g_snapGrid = false;
bool g_showGuide = false;
float g_zoom = 1.0f;
POINT g_lastPos = {0,0};
POINT g_originPos = {400,300};
int g_clientW = 800, g_clientH = 600;
float g_scaleX = 1.0f, g_scaleY = 1.0f;
int g_screenW = 1920, g_screenH = 1080;
float g_sensX = 1.0f, g_sensY = 1.0f;
int g_deadZone = 3;
int g_walkDist = 40;
int g_runDist = 110;
int g_sprintDelay = 100;
bool g_autoRun = false;
float g_smoothing = 0.5f;
float g_acceleration = 1.0f;
int g_maxSwipe = 200;
int g_pollingRate = 250;
bool g_originMarker = true;
int g_swipeLength = 50;
int g_swipeTime = 10;
int g_resetTime = 5;
bool g_debugCam = false;
int g_rotationLimit = 360;
bool g_motionSmooth = true;
int g_opacity = 70;
bool g_darkMode = true;
bool g_showStatus = true;
bool g_fpsToggled = false;
int g_fpsToggleKey = VK_F8;
int g_hotkeyExit = 1;
bool g_autoSave = true;
bool g_autoLoad = true;
bool g_startup = false;
bool g_tray = false;
HWND g_statusBar = NULL;
bool g_adbConnected = false;
char g_deviceName[256] = "Unknown";

// ===== HÀM GỬI LỆNH ADB =====
void SendTap(int x, int y) {
    if (!g_adbConnected) return;
    char cmd[256];
    sprintf(cmd, "adb shell input tap %d %d", (int)(x*g_scaleX), (int)(y*g_scaleY));
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi;
    CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    WaitForSingleObject(pi.hProcess, 100);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
}

void SendSwipe(int x1, int y1, int x2, int y2, int dur=50) {
    if (!g_adbConnected) return;
    char cmd[256];
    sprintf(cmd, "adb shell input swipe %d %d %d %d %d", 
        (int)(x1*g_scaleX), (int)(y1*g_scaleY),
        (int)(x2*g_scaleX), (int)(y2*g_scaleY), dur);
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi;
    CreateProcessA(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    WaitForSingleObject(pi.hProcess, 100);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
}

// ===== KHAI BÁO PROC =====
LRESULT CALLBACK MainWndProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK ButtonSubclass(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
LRESULT CALLBACK StartDlgProc(HWND, UINT, WPARAM, LPARAM);
LRESULT CALLBACK StatusProc(HWND, UINT, WPARAM, LPARAM);

// ===== TẠO BUTTON =====
void CreateButton(const char* label, int x, int y, bool wasd=false, int wasdType=0, bool isMouse=false, bool isWheel=false, int wheelDir=0) {
    if (g_buttons.size() >= MAX_BUTTONS) return;
    Button btn;
    strcpy(btn.label, label);
    strcpy(btn.originalLabel, label);
    btn.x = x; btn.y = y;
    btn.size = BTN_MIN_SIZE + 4;
    btn.color = RGB(0, 120, 220);
    btn.opacity = g_opacity;
    btn.dragging = false;
    btn.isWASD = wasd;
    btn.wasdType = wasdType;
    btn.isMouse = isMouse;
    btn.isWheel = isWheel;
    btn.wheelDir = wheelDir;
    btn.hold = false;
    btn.doubleClick = false;
    btn.longPress = false;
    btn.longPressTime = 500;
    btn.macroDelay = 100;
    btn.cooldown = 0;
    btn.holdTime = 0;
    btn.clickCount = 0;
    btn.selected = false;
    
    int size = wasd ? WASD_SIZE : btn.size;
    HWND h = CreateWindow(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                          x, y, size, size, g_main, NULL, GetModuleHandle(NULL), NULL);
    btn.hwnd = h;
    g_buttons.push_back(btn);
    Button* p = &g_buttons.back();
    SetWindowLongPtr(h, GWLP_USERDATA, (LONG_PTR)p);
    SetWindowSubclass(h, ButtonSubclass, 0, 0);
}

void DeleteButton(Button* btn) {
    DestroyWindow(btn->hwnd);
    g_buttons.erase(std::remove_if(g_buttons.begin(), g_buttons.end(),
        [btn](const Button& b) { return &b == btn; }), g_buttons.end());
}

void DuplicateButton(Button* src) {
    CreateButton(src->label, src->x + 20, src->y + 20, src->isWASD, src->wasdType, src->isMouse, src->isWheel, src->wheelDir);
    Button* dst = &g_buttons.back();
    dst->size = src->size;
    dst->color = src->color;
    dst->hold = src->hold;
    dst->doubleClick = src->doubleClick;
    dst->longPress = src->longPress;
    dst->longPressTime = src->longPressTime;
    dst->macro = src->macro;
    dst->macroDelay = src->macroDelay;
    dst->cooldown = src->cooldown;
}

// ===== DIALOG THÊM PHÍM =====
void ShowKeyDialog() {
    HWND dlg = CreateWindow(L"DIALOG", L"Add Key", WS_OVERLAPPED | WS_SYSMENU,
                            200, 200, 250, 180, g_main, NULL, GetModuleHandle(NULL), NULL);
    CreateWindow(L"STATIC", L"Key:", WS_CHILD | WS_VISIBLE, 10, 10, 60, 20, dlg, NULL, NULL, NULL);
    HWND edt = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER, 80, 10, 50, 22, dlg, (HMENU)ID_TXT_KEY, NULL, NULL);
    CreateWindow(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE, 80, 50, 60, 25, dlg, (HMENU)ID_DLG_KEY, NULL, NULL);
    CreateWindow(L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE, 150, 50, 60, 25, dlg, (HMENU)ID_DLG_KEY+1, NULL, NULL);
    CreateWindow(L"CHECKBOX", L"Hold", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 10, 90, 80, 20, dlg, (HMENU)ID_HOLD, NULL, NULL);
    CreateWindow(L"CHECKBOX", L"Double Click", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 100, 90, 100, 20, dlg, (HMENU)ID_DOUBLE_CLICK, NULL, NULL);
    CreateWindow(L"CHECKBOX", L"Long Press", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 10, 120, 100, 20, dlg, (HMENU)ID_LONG_PRESS, NULL, NULL);
    SetWindowLongPtr(dlg, GWLP_USERDATA, (LONG_PTR)edt);
    ShowWindow(dlg, SW_SHOW);
}

void ShowMacroDialog(Button* btn) {
    HWND dlg = CreateWindow(L"DIALOG", L"Macro Editor", WS_OVERLAPPED | WS_SYSMENU,
                            300, 200, 400, 300, g_main, NULL, GetModuleHandle(NULL), NULL);
    CreateWindow(L"STATIC", L"Commands (one per line):", WS_CHILD | WS_VISIBLE, 10, 10, 200, 20, dlg, NULL, NULL, NULL);
    HWND edt = CreateWindow(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL,
                            10, 35, 300, 180, dlg, NULL, NULL, NULL);
    CreateWindow(L"BUTTON", L"Save", WS_CHILD | WS_VISIBLE, 10, 230, 80, 25, dlg, (HMENU)ID_SAVE, NULL, NULL);
    CreateWindow(L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE, 100, 230, 80, 25, dlg, (HMENU)ID_LOAD, NULL, NULL);
    SetWindowLongPtr(dlg, GWLP_USERDATA, (LONG_PTR)btn);
    ShowWindow(dlg, SW_SHOW);
}

// ===== LƯU / TẢI CẤU HÌNH (CƠ BẢN) =====
void SaveConfig() {
    std::string fname = g_currentProfile + ".json";
    std::ofstream f(fname);
    f << "{\n";
    f << "  \"mode\":\"" << (g_fpsMode ? "fps" : "normal") << "\",\n";
    f << "  \"resolution\":\"" << g_screenW << "x" << g_screenH << "\",\n";
    f << "  \"opacity\":" << g_opacity << ",\n";
    f << "  \"sensitivityX\":" << g_sensX << ",\n";
    f << "  \"sensitivityY\":" << g_sensY << ",\n";
    f << "  \"deadZone\":" << g_deadZone << ",\n";
    f << "  \"walkDistance\":" << g_walkDist << ",\n";
    f << "  \"runDistance\":" << g_runDist << ",\n";
    f << "  \"sprintDelay\":" << g_sprintDelay << ",\n";
    f << "  \"autoRun\":" << (g_autoRun ? "true" : "false") << ",\n";
    f << "  \"smoothing\":" << g_smoothing << ",\n";
    f << "  \"acceleration\":" << g_acceleration << ",\n";
    f << "  \"maxSwipe\":" << g_maxSwipe << ",\n";
    f << "  \"pollingRate\":" << g_pollingRate << ",\n";
    f << "  \"originMarker\":" << (g_originMarker ? "true" : "false") << ",\n";
    f << "  \"originX\":" << g_originPos.x << ",\n";
    f << "  \"originY\":" << g_originPos.y << ",\n";
    f << "  \"swipeLength\":" << g_swipeLength << ",\n";
    f << "  \"swipeTime\":" << g_swipeTime << ",\n";
    f << "  \"resetTime\":" << g_resetTime << ",\n";
    f << "  \"debugCam\":" << (g_debugCam ? "true" : "false") << ",\n";
    f << "  \"rotationLimit\":" << g_rotationLimit << ",\n";
    f << "  \"motionSmooth\":" << (g_motionSmooth ? "true" : "false") << ",\n";
    f << "  \"buttons\":[\n";
    for (size_t i = 0; i < g_buttons.size(); i++) {
        Button &b = g_buttons[i];
        f << "    {\n";
        f << "      \"type\":\"" << (b.isWASD ? "wasd" : b.isMouse ? "mouse" : b.isWheel ? "wheel" : "key") << "\",\n";
        f << "      \"label\":\"" << b.label << "\",\n";
        f << "      \"x\":" << b.x << ",\n";
        f << "      \"y\":" << b.y << ",\n";
        f << "      \"size\":" << b.size << ",\n";
        f << "      \"color\":\"" << std::hex << (b.color & 0xFFFFFF) << "\",\n";
        f << "      \"hold\":" << (b.hold ? "true" : "false") << ",\n";
        f << "      \"doubleClick\":" << (b.doubleClick ? "true" : "false") << ",\n";
        f << "      \"longPress\":" << (b.longPress ? "true" : "false") << ",\n";
        f << "      \"longPressTime\":" << b.longPressTime << ",\n";
        f << "      \"macroDelay\":" << b.macroDelay << ",\n";
        f << "      \"cooldown\":" << b.cooldown << "\n";
        f << "    }";
        if (i < g_buttons.size() - 1) f << ",";
        f << "\n";
    }
    f << "  ]\n}\n";
    f.close();
}

void LoadConfig(const char* fname = NULL) {
    std::string file = fname ? fname : (g_currentProfile + ".json");
    std::ifstream f(file);
    if (!f) return;
    // Xóa button cũ
    for (auto &b : g_buttons) DestroyWindow(b.hwnd);
    g_buttons.clear();
    // Đọc tham số (bỏ qua button)
    std::string line;
    while (std::getline(f, line)) {
        if (line.find("\"resolution\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"resolution\":\"%dx%d\",", &g_screenW, &g_screenH);
        }
        else if (line.find("\"opacity\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"opacity\":%d,", &g_opacity);
        }
        else if (line.find("\"sensitivityX\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"sensitivityX\":%f,", &g_sensX);
        }
        else if (line.find("\"sensitivityY\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"sensitivityY\":%f,", &g_sensY);
        }
        else if (line.find("\"deadZone\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"deadZone\":%d,", &g_deadZone);
        }
        else if (line.find("\"walkDistance\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"walkDistance\":%d,", &g_walkDist);
        }
        else if (line.find("\"runDistance\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"runDistance\":%d,", &g_runDist);
        }
        else if (line.find("\"sprintDelay\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"sprintDelay\":%d,", &g_sprintDelay);
        }
        else if (line.find("\"smoothing\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"smoothing\":%f,", &g_smoothing);
        }
        else if (line.find("\"acceleration\"") != std::string::npos) {
            sscanf(line.c_str(), "  \"acceleration\":%f,", &g_acceleration);
        }
        // Có thể thêm đọc các tham số khác nếu cần
    }
    f.close();
}

// ===== CẬP NHẬT STATUS BAR =====
void UpdateStatus() {
    if (g_statusBar) {
        char buf[512];
        sprintf(buf, "FPS: %s | Overlay: %s | ADB: %s | Device: %s | Buttons: %d",
            g_fpsMode ? (g_fpsToggled ? "OFF" : "ON") : "N/A",
            g_overlayVisible ? "Visible" : "Hidden",
            g_adbConnected ? "Connected" : "Disconnected",
            g_deviceName,
            (int)g_buttons.size());
        SetWindowTextA(g_statusBar, buf);
    }
}

// ===== START DIALOG PROCEDURE =====
LRESULT CALLBACK StartDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            CheckRadioButton(hwnd, ID_MODE_NORMAL, ID_MODE_FPS, ID_MODE_NORMAL);
            SetWindowText(hwnd, L"Scrcpy Mapper Ultimate");
            CreateWindow(L"STATIC", L"Select Mode:", WS_CHILD | WS_VISIBLE, 20, 20, 120, 20, hwnd, NULL, NULL, NULL);
            CreateWindow(L"BUTTON", L"Normal Mode", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 
                         20, 45, 120, 25, hwnd, (HMENU)ID_MODE_NORMAL, NULL, NULL);
            CreateWindow(L"BUTTON", L"FPS Mode", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON,
                         20, 75, 120, 25, hwnd, (HMENU)ID_MODE_FPS, NULL, NULL);
            CreateWindow(L"BUTTON", L"Start", WS_CHILD | WS_VISIBLE, 80, 120, 80, 30, hwnd, (HMENU)ID_START, NULL, NULL);
            CreateWindow(L"STATIC", L"Hotkeys:", WS_CHILD | WS_VISIBLE, 20, 170, 200, 20, hwnd, NULL, NULL, NULL);
            CreateWindow(L"STATIC", L"Exit: Ctrl+Shift+1", WS_CHILD | WS_VISIBLE, 30, 190, 150, 20, hwnd, NULL, NULL, NULL);
            CreateWindow(L"STATIC", L"Toggle Overlay: F10", WS_CHILD | WS_VISIBLE, 30, 210, 150, 20, hwnd, NULL, NULL, NULL);
            CreateWindow(L"STATIC", L"FPS Toggle: F8", WS_CHILD | WS_VISIBLE, 30, 230, 150, 20, hwnd, NULL, NULL, NULL);
            return 0;
        }
        case WM_COMMAND: {
            if (LOWORD(wParam) == ID_START) {
                g_fpsMode = (IsDlgButtonChecked(hwnd, ID_MODE_FPS) == BST_CHECKED);
                g_running = true;
                ShowWindow(g_main, SW_SHOW);
                ShowWindow(hwnd, SW_HIDE);
                LoadConfig();
                UpdateStatus();
                return 0;
            }
            break;
        }
        case WM_CLOSE: {
            DestroyWindow(hwnd);
            PostQuitMessage(0);
            return 0;
        }
        case WM_DESTROY: {
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ===== MAIN WINDOW PROCEDURE =====
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            HMENU hMenu = CreateMenu();
            HMENU hAdd = CreatePopupMenu();
            AppendMenu(hAdd, MF_STRING, ID_ADD_KEY, L"Add Key");
            AppendMenu(hAdd, MF_STRING, ID_ADD_WASD, L"Add WASD");
            AppendMenu(hAdd, MF_STRING, ID_ADD_LMB, L"Left Mouse");
            AppendMenu(hAdd, MF_STRING, ID_ADD_RMB, L"Right Mouse");
            AppendMenu(hAdd, MF_STRING, ID_ADD_WHEELUP, L"Wheel Up");
            AppendMenu(hAdd, MF_STRING, ID_ADD_WHEELDOWN, L"Wheel Down");
            AppendMenu(hAdd, MF_STRING, ID_MIDDLE_MOUSE, L"Middle Mouse");
            AppendMenu(hAdd, MF_STRING, ID_MOUSE4, L"Mouse Button 4");
            AppendMenu(hAdd, MF_STRING, ID_MOUSE5, L"Mouse Button 5");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hAdd, L"Add");
            
            HMENU hEdit = CreatePopupMenu();
            AppendMenu(hEdit, MF_STRING, ID_DELETE, L"Delete Selected");
            AppendMenu(hEdit, MF_STRING, ID_DUPLICATE, L"Duplicate Selected");
            AppendMenu(hEdit, MF_STRING, ID_RENAME, L"Rename");
            AppendMenu(hEdit, MF_SEPARATOR, 0, NULL);
            AppendMenu(hEdit, MF_STRING, ID_RESIZE, L"Resize");
            AppendMenu(hEdit, MF_STRING, ID_COLOR, L"Color");
            AppendMenu(hEdit, MF_STRING, ID_OPACITY, L"Opacity");
            AppendMenu(hEdit, MF_SEPARATOR, 0, NULL);
            AppendMenu(hEdit, MF_STRING, ID_HOLD, L"Hold Mode");
            AppendMenu(hEdit, MF_STRING, ID_DOUBLE_CLICK, L"Double Click");
            AppendMenu(hEdit, MF_STRING, ID_LONG_PRESS, L"Long Press");
            AppendMenu(hEdit, MF_STRING, ID_MACRO, L"Macro");
            AppendMenu(hEdit, MF_STRING, ID_COOLDOWN, L"Cooldown");
            AppendMenu(hEdit, MF_SEPARATOR, 0, NULL);
            AppendMenu(hEdit, MF_STRING, ID_LOCK, L"Lock Layout");
            AppendMenu(hEdit, MF_STRING, ID_UNLOCK, L"Unlock Layout");
            AppendMenu(hEdit, MF_STRING, ID_GRID, L"Show Grid");
            AppendMenu(hEdit, MF_STRING, ID_SNAP, L"Snap Grid");
            AppendMenu(hEdit, MF_STRING, ID_GUIDE, L"Guide Lines");
            AppendMenu(hEdit, MF_STRING, ID_ZOOM, L"Zoom");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hEdit, L"Edit");
            
            HMENU hFile = CreatePopupMenu();
            AppendMenu(hFile, MF_STRING, ID_SAVE, L"Save");
            AppendMenu(hFile, MF_STRING, ID_LOAD, L"Load");
            AppendMenu(hFile, MF_STRING, ID_PROFILE, L"Switch Profile");
            AppendMenu(hFile, MF_STRING, ID_PROFILE_RENAME, L"Rename Profile");
            AppendMenu(hFile, MF_STRING, ID_PROFILE_DELETE, L"Delete Profile");
            AppendMenu(hFile, MF_STRING, ID_PROFILE_DUP, L"Duplicate Profile");
            AppendMenu(hFile, MF_SEPARATOR, 0, NULL);
            AppendMenu(hFile, MF_STRING, ID_BACKUP, L"Backup");
            AppendMenu(hFile, MF_STRING, ID_EXPORT, L"Export");
            AppendMenu(hFile, MF_STRING, ID_IMPORT, L"Import");
            AppendMenu(hFile, MF_SEPARATOR, 0, NULL);
            AppendMenu(hFile, MF_STRING, ID_CALIB, L"Calibration");
            AppendMenu(hFile, MF_STRING, ID_TEST_TOUCH, L"Test Touch");
            AppendMenu(hFile, MF_STRING, ID_TEST_SWIPE, L"Test Swipe");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFile, L"File");
            
            HMENU hSettings = CreatePopupMenu();
            AppendMenu(hSettings, MF_STRING, ID_SENSITIVITY, L"Sensitivity");
            AppendMenu(hSettings, MF_STRING, ID_DEADZONE, L"Dead Zone");
            AppendMenu(hSettings, MF_STRING, ID_WALK_DIST, L"Walk Dist");
            AppendMenu(hSettings, MF_STRING, ID_RUN_DIST, L"Run Dist");
            AppendMenu(hSettings, MF_STRING, ID_SPRINT_DELAY, L"Sprint Delay");
            AppendMenu(hSettings, MF_STRING, ID_AUTO_RUN, L"Auto Run");
            AppendMenu(hSettings, MF_SEPARATOR, 0, NULL);
            AppendMenu(hSettings, MF_STRING, ID_SMOOTHING, L"Camera Smoothing");
            AppendMenu(hSettings, MF_STRING, ID_ACCELERATION, L"Mouse Acceleration");
            AppendMenu(hSettings, MF_STRING, ID_MAX_SWIPE, L"Max Swipe Distance");
            AppendMenu(hSettings, MF_STRING, ID_POLLING, L"Polling Rate");
            AppendMenu(hSettings, MF_SEPARATOR, 0, NULL);
            AppendMenu(hSettings, MF_STRING, ID_ORIGIN_MARKER, L"Origin Marker");
            AppendMenu(hSettings, MF_STRING, ID_ORIGIN_POS, L"Origin Position");
            AppendMenu(hSettings, MF_STRING, ID_SWIPE_LENGTH, L"Swipe Length");
            AppendMenu(hSettings, MF_STRING, ID_SWIPE_TIME, L"Swipe Time");
            AppendMenu(hSettings, MF_STRING, ID_RESET_TIME, L"Reset Time");
            AppendMenu(hSettings, MF_STRING, ID_ROTATION_LIMIT, L"Rotation Limit");
            AppendMenu(hSettings, MF_STRING, ID_MOTION_SMOOTH, L"Motion Smooth");
            AppendMenu(hSettings, MF_STRING, ID_DEBUG_CAM, L"Debug Camera");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hSettings, L"Settings");
            
            HMENU hView = CreatePopupMenu();
            AppendMenu(hView, MF_STRING, ID_DARK_MODE, L"Dark Mode");
            AppendMenu(hView, MF_STRING, ID_LIGHT_MODE, L"Light Mode");
            AppendMenu(hView, MF_STRING, ID_STATUS_BAR, L"Status Bar");
            AppendMenu(hView, MF_STRING, ID_FPS_STATUS, L"FPS Status");
            AppendMenu(hView, MF_STRING, ID_OVERLAY_STATUS, L"Overlay Status");
            AppendMenu(hView, MF_STRING, ID_ADB_STATUS, L"ADB Status");
            AppendMenu(hView, MF_STRING, ID_DEVICE_STATUS, L"Device Status");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hView, L"View");
            
            HMENU hHotkey = CreatePopupMenu();
            AppendMenu(hHotkey, MF_STRING, ID_HOTKEY_SET, L"Set Hotkey");
            AppendMenu(hHotkey, MF_STRING, ID_HOTKEY_RESET, L"Reset Hotkey");
            AppendMenu(hHotkey, MF_STRING, ID_HOTKEY_DISABLE, L"Disable Hotkey");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hHotkey, L"Hotkeys");
            
            HMENU hTools = CreatePopupMenu();
            AppendMenu(hTools, MF_STRING, ID_STARTUP, L"Startup");
            AppendMenu(hTools, MF_STRING, ID_TRAY, L"Minimize to Tray");
            AppendMenu(hTools, MF_STRING, ID_UPDATE, L"Check Update");
            AppendMenu(hTools, MF_STRING, ID_BACKUP_RESTORE, L"Restore Backup");
            AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hTools, L"Tools");
            
            SetMenu(hwnd, hMenu);
            
            g_statusBar = CreateWindow(STATUSCLASSNAME, L"Ready",
                WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
                0, 0, 0, 0, hwnd, NULL, GetModuleHandle(NULL), NULL);
            
            UpdateStatus();
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            HWND hCtrl = (HWND)lParam;
            if (id == ID_ADD_KEY) ShowKeyDialog();
            else if (id == ID_ADD_WASD) CreateButton("WASD", 300, 200, true, 0);
            else if (id == ID_ADD_LMB) CreateButton("LMB", 200, 200, false, 0, true);
            else if (id == ID_ADD_RMB) CreateButton("RMB", 250, 200, false, 0, true);
            else if (id == ID_ADD_WHEELUP) CreateButton("WHEEL+", 300, 250, false, 0, false, true, 1);
            else if (id == ID_ADD_WHEELDOWN) CreateButton("WHEEL-", 350, 250, false, 0, false, true, -1);
            else if (id == ID_MIDDLE_MOUSE) CreateButton("MMB", 400, 200, false, 0, true);
            else if (id == ID_MOUSE4) CreateButton("M4", 450, 200, false, 0, true);
            else if (id == ID_MOUSE5) CreateButton("M5", 500, 200, false, 0, true);
            else if (id == ID_DELETE) {
                for (auto it = g_buttons.begin(); it != g_buttons.end();) {
                    if (it->selected) { DestroyWindow(it->hwnd); it = g_buttons.erase(it); }
                    else ++it;
                }
            }
            else if (id == ID_DUPLICATE) {
                std::vector<Button> toDup;
                for (auto &b : g_buttons) if (b.selected) toDup.push_back(b);
                for (auto &b : toDup) DuplicateButton(&b);
            }
            else if (id == ID_RENAME) {}
            else if (id == ID_LOCK) g_layoutLocked = true;
            else if (id == ID_UNLOCK) g_layoutLocked = false;
            else if (id == ID_GRID) g_showGrid = !g_showGrid;
            else if (id == ID_SNAP) g_snapGrid = !g_snapGrid;
            else if (id == ID_GUIDE) g_showGuide = !g_showGuide;
            else if (id == ID_ZOOM) { g_zoom = (g_zoom == 1.0f) ? 1.5f : 1.0f; }
            else if (id == ID_SAVE) SaveConfig();
            else if (id == ID_LOAD) LoadConfig();
            else if (id == ID_PROFILE) {}
            else if (id == ID_PROFILE_RENAME) {}
            else if (id == ID_PROFILE_DELETE) {}
            else if (id == ID_PROFILE_DUP) {}
            else if (id == ID_BACKUP) {
                SaveConfig();
                CopyFileA((g_currentProfile + ".json").c_str(), (g_currentProfile + ".backup").c_str(), FALSE);
            }
            else if (id == ID_EXPORT) {}
            else if (id == ID_IMPORT) {}
            else if (id == ID_CALIB) {
                char buf[32];
                sprintf(buf, "%dx%d", g_screenW, g_screenH);
            }
            else if (id == ID_TEST_TOUCH) {
                SendTap(g_clientW/2, g_clientH/2);
            }
            else if (id == ID_TEST_SWIPE) {
                SendSwipe(g_clientW/2, g_clientH/2, g_clientW/2+100, g_clientH/2, 100);
            }
            else if (id == ID_SENSITIVITY) {
                char buf[16]; sprintf(buf, "%.1f", g_sensX);
            }
            else if (id == ID_DEADZONE) {
                char buf[16]; sprintf(buf, "%d", g_deadZone);
            }
            else if (id == ID_WALK_DIST) {
                char buf[16]; sprintf(buf, "%d", g_walkDist);
            }
            else if (id == ID_RUN_DIST) {
                char buf[16]; sprintf(buf, "%d", g_runDist);
            }
            else if (id == ID_SPRINT_DELAY) {
                char buf[16]; sprintf(buf, "%d", g_sprintDelay);
            }
            else if (id == ID_AUTO_RUN) {
                g_autoRun = !g_autoRun;
            }
            else if (id == ID_SMOOTHING) {
                char buf[16]; sprintf(buf, "%.1f", g_smoothing);
            }
            else if (id == ID_ACCELERATION) {
                char buf[16]; sprintf(buf, "%.1f", g_acceleration);
            }
            else if (id == ID_MAX_SWIPE) {
                char buf[16]; sprintf(buf, "%d", g_maxSwipe);
            }
            else if (id == ID_POLLING) {}
            else if (id == ID_ORIGIN_MARKER) {
                g_originMarker = !g_originMarker;
            }
            else if (id == ID_ORIGIN_POS) {}
            else if (id == ID_SWIPE_LENGTH) {
                char buf[16]; sprintf(buf, "%d", g_swipeLength);
            }
            else if (id == ID_SWIPE_TIME) {
                char buf[16]; sprintf(buf, "%d", g_swipeTime);
            }
            else if (id == ID_RESET_TIME) {
                char buf[16]; sprintf(buf, "%d", g_resetTime);
            }
            else if (id == ID_ROTATION_LIMIT) {
                char buf[16]; sprintf(buf, "%d", g_rotationLimit);
            }
            else if (id == ID_MOTION_SMOOTH) {
                g_motionSmooth = !g_motionSmooth;
            }
            else if (id == ID_DEBUG_CAM) {
                g_debugCam = !g_debugCam;
            }
            else if (id == ID_DARK_MODE) {
                g_darkMode = true;
            }
            else if (id == ID_LIGHT_MODE) {
                g_darkMode = false;
            }
            else if (id == ID_STATUS_BAR) {
                g_showStatus = !g_showStatus;
                ShowWindow(g_statusBar, g_showStatus ? SW_SHOW : SW_HIDE);
            }
            else if (id == ID_FPS_STATUS) {}
            else if (id == ID_OVERLAY_STATUS) {}
            else if (id == ID_ADB_STATUS) {}
            else if (id == ID_DEVICE_STATUS) {}
            else if (id == ID_HOTKEY_SET) {}
            else if (id == ID_HOTKEY_RESET) {}
            else if (id == ID_HOTKEY_DISABLE) {}
            else if (id == ID_STARTUP) { g_startup = !g_startup; }
            else if (id == ID_TRAY) { g_tray = !g_tray; }
            else if (id == ID_UPDATE) {}
            else if (id == ID_BACKUP_RESTORE) {}
            else if (id == ID_DLG_KEY) {
                HWND dlg = GetParent(hCtrl);
                HWND edt = (HWND)GetWindowLongPtr(dlg, GWLP_USERDATA);
                wchar_t wbuf[32]; GetWindowTextW(edt, wbuf, 32);
                char buf[32]; wcstombs(buf, wbuf, 32);
                if (strlen(buf) > 0) CreateButton(buf, 150 + g_buttons.size()*10, 150 + g_buttons.size()*5);
                DestroyWindow(dlg);
            }
            else if (id == ID_DLG_KEY + 1) {
                DestroyWindow(GetParent(hCtrl));
            }
            UpdateStatus();
            break;
        }
        case WM_KEYDOWN: {
            if (wParam == VK_F10) {
                g_overlayVisible = !g_overlayVisible;
                ShowWindow(hwnd, g_overlayVisible ? SW_SHOW : SW_HIDE);
                UpdateStatus();
            }
            if (wParam == g_fpsToggleKey && g_fpsMode) {
                g_fpsToggled = !g_fpsToggled;
                if (g_fpsToggled) {
                    ShowCursor(TRUE);
                    ClipCursor(NULL);
                    g_cursorLocked = false;
                } else {
                    RECT rc; GetWindowRect(hwnd, &rc);
                    ClipCursor(&rc);
                    ShowCursor(FALSE);
                    g_cursorLocked = true;
                }
                UpdateStatus();
            }
            if (GetKeyState(VK_CONTROL) & 0x8000 && GetKeyState(VK_SHIFT) & 0x8000 && wParam == '1') {
                PostQuitMessage(0);
            }
            
            // XỬ LÝ PHÍM WASD
            if (!g_layoutLocked && !g_fpsMode) {
                // Tìm button WASD (nếu có)
                Button* wasdBtn = NULL;
                for (auto &b : g_buttons) {
                    if (b.isWASD) { wasdBtn = &b; break; }
                }
                if (wasdBtn) {
                    int cx = wasdBtn->x + wasdBtn->size/2;
                    int cy = wasdBtn->y + wasdBtn->size/2;
                    int len = (GetKeyState(VK_SHIFT) & 0x8000) ? g_runDist : g_walkDist;
                    int angle = -1;
                    if (wParam == 'W') angle = -90;
                    else if (wParam == 'S') angle = 90;
                    else if (wParam == 'A') angle = 180;
                    else if (wParam == 'D') angle = 0;
                    if (angle != -1) {
                        int dx = (int)(len * cos(angle * 3.14159f / 180));
                        int dy = (int)(len * sin(angle * 3.14159f / 180));
                        SendSwipe(cx, cy, cx + dx, cy + dy, 80);
                    }
                }
            }
            // XỬ LÝ PHÍM THƯỜNG
            if (!g_layoutLocked) {
                for (auto &b : g_buttons) {
                    if (b.isWASD || b.isMouse || b.isWheel) continue;
                    char key = toupper(b.label[0]);
                    if (key == wParam || (wParam >= 'A' && wParam <= 'Z' && key == wParam)) {
                        int cx = b.x + b.size/2;
                        int cy = b.y + b.size/2;
                        if (GetKeyState(VK_SHIFT) & 0x8000) {
                            int len = g_runDist;
                            int angle = 0;
                            if (key == 'A') angle = 180;
                            else if (key == 'D') angle = 0;
                            else if (key == 'W') angle = -90;
                            else if (key == 'S') angle = 90;
                            else { SendTap(cx, cy); break; }
                            int dx = (int)(len * cos(angle*3.14159f/180));
                            int dy = (int)(len * sin(angle*3.14159f/180));
                            SendSwipe(cx, cy, cx+dx, cy+dy, 80);
                        } else {
                            SendTap(cx, cy);
                        }
                        break;
                    }
                }
            }
            break;
        }
        case WM_MOUSEMOVE: {
            if (g_fpsMode && g_cursorLocked && !g_fpsToggled) {
                POINT pt; GetCursorPos(&pt);
                if (g_lastPos.x == 0 && g_lastPos.y == 0) { g_lastPos = pt; break; }
                int dx = pt.x - g_lastPos.x;
                int dy = pt.y - g_lastPos.y;
                if (abs(dx) > g_deadZone || abs(dy) > g_deadZone) {
                    int cx = g_clientW/2, cy = g_clientH/2;
                    int len = (int)sqrt(dx*dx + dy*dy) * 0.3f * g_sensX;
                    int angle = (int)(atan2(dy, dx) * 180 / 3.14159f);
                    int maxLen = g_maxSwipe;
                    if (len > maxLen) len = maxLen;
                    int nx = cx + (int)(len * cos(angle*3.14159f/180));
                    int ny = cy + (int)(len * sin(angle*3.14159f/180));
                    SendSwipe(cx, cy, nx, ny, g_swipeTime);
                }
                g_lastPos = pt;
                RECT rc; GetWindowRect(hwnd, &rc);
                SetCursorPos(rc.left + g_clientW/2, rc.top + g_clientH/2);
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            if (!g_cursorLocked && g_fpsMode && !g_fpsToggled) {
                g_cursorLocked = true;
                ShowCursor(FALSE);
                RECT rc; GetWindowRect(hwnd, &rc);
                ClipCursor(&rc);
                g_lastPos = {0,0};
                SetCursorPos(rc.left + g_clientW/2, rc.top + g_clientH/2);
                UpdateStatus();
            }
            for (auto &b : g_buttons) {
                if (strcmp(b.label, "LMB") == 0) {
                    SendTap(b.x + b.size/2, b.y + b.size/2);
                    break;
                }
            }
            break;
        }
        case WM_RBUTTONDOWN: {
            for (auto &b : g_buttons) {
                if (strcmp(b.label, "RMB") == 0) {
                    SendTap(b.x + b.size/2, b.y + b.size/2);
                    break;
                }
            }
            break;
        }
        case WM_MBUTTONDOWN: {
            for (auto &b : g_buttons) {
                if (strcmp(b.label, "MMB") == 0) {
                    SendTap(b.x + b.size/2, b.y + b.size/2);
                    break;
                }
            }
            break;
        }
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            for (auto &b : g_buttons) {
                if (b.isWheel) {
                    if ((delta > 0 && b.wheelDir == 1) || (delta < 0 && b.wheelDir == -1)) {
                        SendTap(b.x + b.size/2, b.y + b.size/2);
                        break;
                    }
                }
            }
            break;
        }
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
            if (g_showGrid) {
                HPEN pen = CreatePen(PS_DOT, 1, RGB(100,100,100));
                SelectObject(hdc, pen);
                for (int x = 0; x < g_clientW; x += 20) {
                    MoveToEx(hdc, x, 0, NULL);
                    LineTo(hdc, x, g_clientH);
                }
                for (int y = 0; y < g_clientH; y += 20) {
                    MoveToEx(hdc, 0, y, NULL);
                    LineTo(hdc, g_clientW, y);
                }
                DeleteObject(pen);
            }
            if (g_showGuide) {
                HPEN pen = CreatePen(PS_SOLID, 1, RGB(200,200,200));
                SelectObject(hdc, pen);
                MoveToEx(hdc, g_clientW/2, 0, NULL);
                LineTo(hdc, g_clientW/2, g_clientH);
                MoveToEx(hdc, 0, g_clientH/2, NULL);
                LineTo(hdc, g_clientW, g_clientH/2);
                DeleteObject(pen);
            }
            if (g_originMarker) {
                HBRUSH brush = CreateSolidBrush(RGB(255,0,0));
                SelectObject(hdc, brush);
                Ellipse(hdc, g_originPos.x-5, g_originPos.y-5, g_originPos.x+5, g_originPos.y+5);
                DeleteObject(brush);
            }
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_SIZE: {
            RECT rc; GetClientRect(hwnd, &rc);
            g_clientW = rc.right; g_clientH = rc.bottom;
            g_scaleX = (float)g_screenW / g_clientW;
            g_scaleY = (float)g_screenH / g_clientH;
            SendMessage(g_statusBar, WM_SIZE, 0, 0);
            break;
        }
        case WM_DESTROY: PostQuitMessage(0); break;
        default: return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ===== BUTTON SUBCLASS =====
LRESULT CALLBACK ButtonSubclass(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
    Button* p = (Button*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    if (!p) return DefSubclassProc(hwnd, msg, wParam, lParam);
    
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
            HBRUSH brush = CreateSolidBrush(p->selected ? RGB(255,200,0) : p->color);
            SelectObject(hdc, brush);
            int size = p->isWASD ? WASD_SIZE : p->size;
            if (p->isWASD) {
                int s = size/3;
                Ellipse(hdc, s, s, s*2, s*2);
                RECT r = {s, 0, s*2, s*3};
                FillRect(hdc, &r, brush);
                RECT r2 = {0, s, s*3, s*2};
                FillRect(hdc, &r2, brush);
                SetTextColor(hdc, RGB(255,255,255));
                SetBkMode(hdc, TRANSPARENT);
                RECT rW = {s, 0, s*2, s};
                DrawTextA(hdc, "W", -1, &rW, DT_CENTER | DT_VCENTER);
                RECT rA = {0, s, s, s*2};
                DrawTextA(hdc, "A", -1, &rA, DT_CENTER | DT_VCENTER);
                RECT rS = {s, s*2, s*2, s*3};
                DrawTextA(hdc, "S", -1, &rS, DT_CENTER | DT_VCENTER);
                RECT rD = {s*2, s, s*3, s*2};
                DrawTextA(hdc, "D", -1, &rD, DT_CENTER | DT_VCENTER);
                HBRUSH dot = CreateSolidBrush(RGB(255,255,255));
                SelectObject(hdc, dot);
                Ellipse(hdc, s+5, s+5, s*2-5, s*2-5);
                DeleteObject(dot);
            } else {
                Ellipse(hdc, 0, 0, size, size);
                HPEN pen = CreatePen(PS_SOLID, 2, RGB(255,255,255));
                SelectObject(hdc, pen);
                Ellipse(hdc, 2, 2, size-2, size-2);
                DeleteObject(pen);
                SetTextColor(hdc, RGB(255,255,255));
                SetBkMode(hdc, TRANSPARENT);
                RECT r = {0, 0, size, size};
                DrawTextA(hdc, p->label, -1, &r, DT_CENTER | DT_VCENTER);
                if (p->hold) {
                    RECT rH = {size-15, 0, size, 15};
                    DrawTextA(hdc, "H", -1, &rH, DT_CENTER | DT_VCENTER);
                }
                if (p->doubleClick) {
                    RECT r2 = {size-15, size-15, size, size};
                    DrawTextA(hdc, "2", -1, &r2, DT_CENTER | DT_VCENTER);
                }
                if (p->longPress) {
                    RECT rL = {0, size-15, 15, size};
                    DrawTextA(hdc, "L", -1, &rL, DT_CENTER | DT_VCENTER);
                }
            }
            DeleteObject(brush);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            if (g_layoutLocked) return 0;
            p->selected = !p->selected;
            InvalidateRect(hwnd, NULL, TRUE);
            p->dragging = true;
            p->offX = LOWORD(lParam);
            p->offY = HIWORD(lParam);
            SetCapture(hwnd);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (p->dragging && !g_layoutLocked) {
                POINT pt; GetCursorPos(&pt);
                ScreenToClient(g_main, &pt);
                int newX = pt.x - p->offX;
                int newY = pt.y - p->offY;
                int size = p->isWASD ? WASD_SIZE : p->size;
                if (g_snapGrid) {
                    newX = (newX / 20) * 20;
                    newY = (newY / 20) * 20;
                }
                if (newX < 0) newX = 0; if (newY < 0) newY = 0;
                if (newX + size > g_clientW) newX = g_clientW - size;
                if (newY + size > g_clientH) newY = g_clientH - size;
                SetWindowPos(hwnd, NULL, newX, newY, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                p->x = newX; p->y = newY;
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            p->dragging = false;
            ReleaseCapture();
            return 0;
        }
        case WM_RBUTTONDOWN: {
            HMENU hMenu = CreatePopupMenu();
            AppendMenu(hMenu, MF_STRING, 1, L"Resize 20");
            AppendMenu(hMenu, MF_STRING, 2, L"Resize 24");
            AppendMenu(hMenu, MF_STRING, 3, L"Resize 28");
            AppendMenu(hMenu, MF_STRING, 4, L"Resize 32");
            AppendMenu(hMenu, MF_STRING, 5, L"Resize 36");
            AppendMenu(hMenu, MF_STRING, 6, L"Resize 40");
            AppendMenu(hMenu, MF_STRING, 7, L"Resize 44");
            AppendMenu(hMenu, MF_STRING, 8, L"Resize 48");
            AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hMenu, MF_STRING, 10, L"Color Blue");
            AppendMenu(hMenu, MF_STRING, 11, L"Color Red");
            AppendMenu(hMenu, MF_STRING, 12, L"Color Green");
            AppendMenu(hMenu, MF_STRING, 13, L"Color Yellow");
            AppendMenu(hMenu, MF_STRING, 14, L"Color White");
            AppendMenu(hMenu, MF_STRING, 15, L"Color Orange");
            AppendMenu(hMenu, MF_STRING, 16, L"Color Purple");
            AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hMenu, MF_STRING, 20, L"Hold Mode");
            AppendMenu(hMenu, MF_STRING, 21, L"Double Click");
            AppendMenu(hMenu, MF_STRING, 22, L"Long Press");
            AppendMenu(hMenu, MF_STRING, 23, L"Macro");
            AppendMenu(hMenu, MF_STRING, 24, L"Cooldown");
            AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hMenu, MF_STRING, 30, L"Delete");
            AppendMenu(hMenu, MF_STRING, 31, L"Duplicate");
            AppendMenu(hMenu, MF_STRING, 32, L"Rename");
            
            POINT pt; GetCursorPos(&pt);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD, pt.x, pt.y, 0, hwnd, NULL);
            DestroyMenu(hMenu);
            
            if (cmd >= 1 && cmd <= 8) {
                p->size = 16 + cmd * 4;
                SetWindowPos(hwnd, NULL, p->x, p->y, p->size, p->size, SWP_NOZORDER);
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (cmd >= 10 && cmd <= 16) {
                COLORREF colors[] = {RGB(0,120,220), RGB(220,0,0), RGB(0,220,0), 
                                     RGB(255,200,0), RGB(255,255,255), RGB(255,120,0), RGB(150,0,220)};
                p->color = colors[cmd-10];
                InvalidateRect(hwnd, NULL, TRUE);
            } else if (cmd == 20) { p->hold = !p->hold; InvalidateRect(hwnd, NULL, TRUE); }
            else if (cmd == 21) { p->doubleClick = !p->doubleClick; InvalidateRect(hwnd, NULL, TRUE); }
            else if (cmd == 22) { p->longPress = !p->longPress; InvalidateRect(hwnd, NULL, TRUE); }
            else if (cmd == 23) ShowMacroDialog(p);
            else if (cmd == 24) {
                char buf[16]; sprintf(buf, "%d", p->cooldown);
                // Chỉ hiển thị hộp thoại nhập (có thể mở rộng)
            }
            else if (cmd == 30) { DeleteButton(p); }
            else if (cmd == 31) { DuplicateButton(p); }
            else if (cmd == 32) {}
            return 0;
        }
        default: return DefSubclassProc(hwnd, msg, wParam, lParam);
    }
}

// ===== WINMAIN =====
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmdLine, int nCmdShow) {
    INITCOMMONCONTROLSEX icex = {sizeof(icex), ICC_STANDARD_CLASSES | ICC_BAR_CLASSES};
    InitCommonControlsEx(&icex);

    // Kiểm tra ADB (giả định kết nối)
    STARTUPINFOA si = {sizeof(si)};
    PROCESS_INFORMATION pi;
    CreateProcessA(NULL, "adb devices", NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    WaitForSingleObject(pi.hProcess, 1000);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread);
    g_adbConnected = true; // Tạm đặt true, có thể kiểm tra output thực tế

    // Đăng ký class cho Start Dialog
    WNDCLASS startClass = {0};
    startClass.lpfnWndProc = StartDlgProc;
    startClass.hInstance = hInst;
    startClass.hbrBackground = (HBRUSH)(COLOR_WINDOW+1);
    startClass.lpszClassName = L"StartDlgClass";
    RegisterClass(&startClass);

    g_startDlg = CreateWindowEx(0, L"StartDlgClass", L"Scrcpy Mapper Ultimate",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 300, 300,
        NULL, NULL, hInst, NULL);
    ShowWindow(g_startDlg, SW_SHOW);

    // Đăng ký class cho main window
    WNDCLASS wc = {0};
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)CreateSolidBrush(RGB(0,0,0));
    wc.lpszClassName = L"OverlayClass";
    RegisterClass(&wc);

    g_main = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST,
        L"OverlayClass", L"Scrcpy Mapper Ultimate",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
        0, 0, 800, 600, NULL, NULL, hInst, NULL
    );
    SetLayeredWindowAttributes(g_main, RGB(0,0,0), (BYTE)(g_opacity * 2.55), LWA_ALPHA);
    ShowWindow(g_main, SW_HIDE);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return msg.wParam;
}