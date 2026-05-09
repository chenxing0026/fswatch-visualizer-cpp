#include "app.h"

HWND ui_settings_create(HWND parent, HINSTANCE hinst) {
    return CreateWindowExW(0, L"FSWPanel", L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, parent, nullptr, hinst, nullptr);
}
void ui_settings_resize(HWND hwnd) { InvalidateRect(hwnd, nullptr, TRUE); }
void ui_settings_refresh(HWND hwnd) { InvalidateRect(hwnd, nullptr, TRUE); }

void ui_settings_paint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc; GetClientRect(hwnd, &rc);
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    SelectObject(mem, bmp);
    FillRect(mem, &rc, g_app.brush_bg);

    SetBkMode(mem, TRANSPARENT);
    SelectObject(mem, g_app.font_bold);
    SetTextColor(mem, CLR_TEXT);
    RECT title = { 0, 0, 400, 28 };
    DrawTextW(mem, L"\x5E94\x7528\x8BBE\x7F6E", -1, &title, DT_LEFT | DT_SINGLELINE);
    SelectObject(mem, g_app.font_normal);
    SetTextColor(mem, CLR_TEXT_DIM);
    RECT sub = { 0, 28, 400, 48 };
    DrawTextW(mem, L"\x4FDD\x7559\x7B56\x7565\x3001\x544A\x8B66\x4E0E\x6027\x80FD", -1, &sub, DT_LEFT | DT_SINGLELINE);

    int half = rc.right / 2 - 8;
    RECT left_panel = { 0, 56, half, rc.bottom };
    RECT right_panel = { half + 16, 56, rc.right, rc.bottom };
    FillRect(mem, &left_panel, g_app.brush_panel);
    FillRect(mem, &right_panel, g_app.brush_panel);

    SelectObject(mem, g_app.font_bold);
    SetTextColor(mem, CLR_TEXT);
    RECT lh = { 8, 64, half - 8, 84 };
    DrawTextW(mem, L"\x6570\x636E\x4FDD\x7559", -1, &lh, DT_LEFT | DT_SINGLELINE);

    SelectObject(mem, g_app.font_normal);
    SetTextColor(mem, CLR_TEXT_DIM);
    wchar_t rd[64], me[64];
    _snwprintf_s(rd, 64, _TRUNCATE, L"\x4FDD\x7559\x5929\x6570\xFF1A%d", g_app.settings.retain_days);
    _snwprintf_s(me, 64, _TRUNCATE, L"\x6700\x5927\x4E8B\x4EF6\x6761\x6570\xFF1A%d", g_app.settings.max_events);
    RECT r1 = { 16, 92, half - 16, 112 };
    DrawTextW(mem, rd, -1, &r1, DT_LEFT | DT_SINGLELINE);
    RECT r2 = { 16, 116, half - 16, 136 };
    DrawTextW(mem, me, -1, &r2, DT_LEFT | DT_SINGLELINE);

    RECT rh = { half + 24, 64, rc.right - 8, 84 };
    DrawTextW(mem, L"\x544A\x8B66\x4E0E\x901A\x77E5", -1, &rh, DT_LEFT | DT_SINGLELINE);
    SetTextColor(mem, CLR_TEXT);
    RECT nr = { half + 24, 92, rc.right - 8, 112 };
    DrawTextW(mem, g_app.settings.system_notifications_enabled ? L"\x7CFB\x7EDF\x901A\x77E5\xFF08\x91CD\x8981\x53D8\x52A8\xFF09\xFF1A\x5DF2\x5F00\x542F" : L"\x7CFB\x7EDF\x901A\x77E5\xFF08\x91CD\x8981\x53D8\x52A8\xFF09\xFF1A\x5DF2\x5173\x95ED", -1, &nr, DT_LEFT | DT_SINGLELINE);

    SetTextColor(mem, CLR_TEXT_DIM);
    RECT igh = { half + 24, 120, rc.right - 8, 140 };
    DrawTextW(mem, L"\x91CD\x8981\x8DEF\x5F84\x5339\x914D\xFF08glob\xFF09\xFF1A", -1, &igh, DT_LEFT | DT_SINGLELINE);
    int gy = 144;
    for (auto& g : g_app.settings.important_globs) {
        SelectObject(mem, g_app.font_mono);
        RECT gr = { half + 32, gy, rc.right - 16, gy + 20 };
        auto wg = std::wstring(g.begin(), g.end());
        DrawTextW(mem, wg.c_str(), -1, &gr, DT_LEFT | DT_SINGLELINE);
        gy += 22;
    }

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    DeleteObject(bmp); DeleteDC(mem);
    EndPaint(hwnd, &ps);
}
