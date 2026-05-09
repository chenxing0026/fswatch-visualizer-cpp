#pragma once
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <memory>
#include <mutex>

#include "models.h"
#include "db.h"
#include "watcher.h"
#include "utils.h"

#define APP_CLASS_NAME L"FSWatchVisualizer"

#define CLR_BG_DARK    RGB(0x18, 0x18, 0x1B)
#define CLR_BG_PANEL   RGB(0x27, 0x27, 0x2A)
#define CLR_BG_INPUT   RGB(0x32, 0x32, 0x38)
#define CLR_TEXT       RGB(0xF4, 0xF4, 0xF5)
#define CLR_TEXT_DIM   RGB(0xA1, 0xA1, 0xAA)
#define CLR_TEXT_MUTED RGB(0x71, 0x71, 0x7A)
#define CLR_BORDER     RGB(0x3F, 0x3F, 0x46)
#define CLR_ACCENT     RGB(0x22, 0xC5, 0x5E)
#define CLR_RED        RGB(0xEF, 0x44, 0x44)
#define CLR_RED_DIM    RGB(0x7F, 0x1D, 0x1D)
#define CLR_AMBER      RGB(0xF5, 0x9E, 0x0B)
#define CLR_INDIGO     RGB(0x63, 0x66, 0xF1)

#define SIDEBAR_WIDTH  240
#define TOPBAR_HEIGHT  56

#define IDC_SIDEBAR     200
#define IDC_TOPBAR      201
#define IDC_BTN_START   300
#define IDC_BTN_CLEAR   301
#define IDC_BTN_APPLY   302
#define IDC_BTN_NEXT    303
#define IDC_BTN_EXPORT  304
#define IDC_BTN_ADD_DIR 305
#define IDC_BTN_SAVE_RULE 306
#define IDC_BTN_SAVE_SETTINGS 307
#define IDC_BTN_BACK    310
#define IDC_BTN_WIN_5M  800
#define IDC_BTN_WIN_1H  801
#define IDC_BTN_WIN_24H 802
#define IDC_EDIT_NEW_PATH 407
#define IDC_CHECK_RECURSIVE 600

struct AppContext {
    HINSTANCE hinst = nullptr;
    HWND hwnd_main = nullptr;
    HWND hwnd_sidebar = nullptr;
    HWND hwnd_topbar = nullptr;
    HWND hwnd_children[4] = {};
    int current_tab = 0;

    Database db;
    Watcher watcher;

    std::vector<WatchedPath> watched_paths;
    std::vector<WatchRule> rules;
    AppSettings settings;

    std::vector<FsEventRecord> live_events;
    std::mutex live_events_mutex;
    OverviewStats overview;

    std::wstring last_error;

    HBRUSH brush_bg = nullptr;
    HBRUSH brush_panel = nullptr;
    HBRUSH brush_input = nullptr;
    HPEN pen_border = nullptr;

    HFONT font_normal = nullptr;
    HFONT font_bold = nullptr;
    HFONT font_mono = nullptr;
    HFONT font_large = nullptr;
    HFONT font_xlarge = nullptr;
};

extern AppContext g_app;

ATOM ui_register_class(HINSTANCE hinst);
HWND ui_create_main_window(HINSTANCE hinst);
LRESULT CALLBACK ui_main_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

HWND ui_dashboard_create(HWND parent, HINSTANCE hinst);
void ui_dashboard_resize(HWND hwnd);
void ui_dashboard_paint(HWND hwnd);
void ui_dashboard_refresh(HWND hwnd);

HWND ui_events_create(HWND parent, HINSTANCE hinst);
void ui_events_resize(HWND hwnd);
void ui_events_refresh(HWND hwnd);

HWND ui_watchconfig_create(HWND parent, HINSTANCE hinst);
void ui_watchconfig_resize(HWND hwnd);
void ui_watchconfig_refresh(HWND hwnd);

HWND ui_settings_create(HWND parent, HINSTANCE hinst);
void ui_settings_resize(HWND hwnd);
void ui_settings_refresh(HWND hwnd);

void ui_tabs_create(HWND parent, HINSTANCE hinst);
void ui_tabs_switch(int index);
void ui_tabs_resize(HWND parent);

void charts_draw_line_chart(HDC hdc, RECT* rect, const OverviewStats* stats);
void charts_draw_pie_chart(HDC hdc, RECT* rect, const OverviewStats* stats);

void ui_events_paint(HWND hwnd);
void ui_watchconfig_paint(HWND hwnd);
void ui_settings_paint(HWND hwnd);
