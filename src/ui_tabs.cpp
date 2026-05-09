#include "app.h"

void ui_tabs_create(HWND parent, HINSTANCE hinst) {
    RECT rc; GetClientRect(parent, &rc);
    g_app.hwnd_sidebar = CreateWindowExW(0, L"FSWSidebar", L"", WS_CHILD | WS_VISIBLE,
        0, 0, SIDEBAR_WIDTH, rc.bottom, parent, reinterpret_cast<HMENU>(IDC_SIDEBAR), hinst, nullptr);
    g_app.hwnd_topbar = CreateWindowExW(0, L"FSWTopbar", L"", WS_CHILD | WS_VISIBLE,
        SIDEBAR_WIDTH, 0, rc.right - SIDEBAR_WIDTH, TOPBAR_HEIGHT, parent, reinterpret_cast<HMENU>(IDC_TOPBAR), hinst, nullptr);

    g_app.hwnd_children[0] = ui_dashboard_create(parent, hinst);
    g_app.hwnd_children[1] = ui_events_create(parent, hinst);
    g_app.hwnd_children[2] = ui_watchconfig_create(parent, hinst);
    g_app.hwnd_children[3] = ui_settings_create(parent, hinst);
    for (int i = 1; i < 4; i++) ShowWindow(g_app.hwnd_children[i], SW_HIDE);
    g_app.current_tab = 0;
}

void ui_tabs_resize(HWND parent) {
    RECT rc; GetClientRect(parent, &rc);
    MoveWindow(g_app.hwnd_sidebar, 0, 0, SIDEBAR_WIDTH, rc.bottom, TRUE);
    MoveWindow(g_app.hwnd_topbar, SIDEBAR_WIDTH, 0, rc.right - SIDEBAR_WIDTH, TOPBAR_HEIGHT, TRUE);
    int cx = SIDEBAR_WIDTH + 16, cy = TOPBAR_HEIGHT + 16;
    int cw = rc.right - SIDEBAR_WIDTH - 32, ch = rc.bottom - TOPBAR_HEIGHT - 32;
    for (int i = 0; i < 4; i++) MoveWindow(g_app.hwnd_children[i], cx, cy, cw, ch, TRUE);
}
