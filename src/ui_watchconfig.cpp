#include "app.h"

HWND ui_watchconfig_create(HWND parent, HINSTANCE hinst) {
    return CreateWindowExW(0, L"FSWPanel", L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, parent, nullptr, hinst, nullptr);
}
void ui_watchconfig_resize(HWND hwnd) { InvalidateRect(hwnd, nullptr, TRUE); }
void ui_watchconfig_refresh(HWND hwnd) { InvalidateRect(hwnd, nullptr, TRUE); }

void ui_watchconfig_paint(HWND hwnd) {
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
    DrawTextW(mem, L"\x76D1\x63A7\x914D\x7F6E", -1, &title, DT_LEFT | DT_SINGLELINE);
    SelectObject(mem, g_app.font_normal);
    SetTextColor(mem, CLR_TEXT_DIM);
    RECT sub = { 0, 28, 400, 48 };
    DrawTextW(mem, L"\x6DFB\x52A0\x76EE\x5F55\x3001\x914D\x7F6E\x9012\x5F52\x4E0E\x8FC7\x6EE4\x89C4\x5219", -1, &sub, DT_LEFT | DT_SINGLELINE);

    int half = rc.right / 2 - 8;
    RECT left_panel = { 0, 56, half, rc.bottom };
    RECT right_panel = { half + 16, 56, rc.right, rc.bottom };

    FillRect(mem, &left_panel, g_app.brush_panel);
    FillRect(mem, &right_panel, g_app.brush_panel);

    SelectObject(mem, g_app.font_bold);
    SetTextColor(mem, CLR_TEXT);
    RECT lh = { 8, 64, half - 8, 84 };
    DrawTextW(mem, L"\x76D1\x542C\x76EE\x5F55", -1, &lh, DT_LEFT | DT_SINGLELINE);

    wchar_t ec[64];
    int enabled = 0;
    for (auto& p : g_app.watched_paths) if (p.enabled) enabled++;
    _snwprintf_s(ec, 64, _TRUNCATE, L"\x5DF2\x542F\x7528\xFF1A%d", enabled);
    SetTextColor(mem, CLR_TEXT_DIM);
    SelectObject(mem, g_app.font_normal);
    RECT lhc = { half - 100, 64, half - 8, 84 };
    DrawTextW(mem, ec, -1, &lhc, DT_RIGHT | DT_SINGLELINE);

    int y = 92;
    if (g_app.watched_paths.empty()) {
        SetTextColor(mem, CLR_TEXT_MUTED);
        RECT empty = { 8, y, half - 8, y + 24 };
        DrawTextW(mem, L"\x8FD8\x6CA1\x6709\x76D1\x542C\x76EE\x5F55\x3002", -1, &empty, DT_LEFT | DT_SINGLELINE);
    } else {
        for (auto& p : g_app.watched_paths) {
            RECT item = { 8, y, half - 8, y + 48 };
            FillRect(mem, &item, g_app.brush_bg);
            SelectObject(mem, g_app.font_mono);
            SetTextColor(mem, CLR_TEXT);
            RECT pr = { 16, y + 4, half - 16, y + 24 };
            DrawTextW(mem, p.path.c_str(), -1, &pr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            SelectObject(mem, g_app.font_normal);
            SetTextColor(mem, CLR_TEXT_DIM);
            RECT mr = { 16, y + 26, half - 16, y + 44 };
            DrawTextW(mem, p.recursive ? L"\x9012\x5F52" : L"\x975E\x9012\x5F52", -1, &mr, DT_LEFT | DT_SINGLELINE);
            y += 52;
        }
    }

    SelectObject(mem, g_app.font_bold);
    SetTextColor(mem, CLR_TEXT);
    RECT rh = { half + 24, 64, rc.right - 8, 84 };
    DrawTextW(mem, L"\x8FC7\x6EE4\x89C4\x5219\xFF08\x5168\x5C40\xFF09", -1, &rh, DT_LEFT | DT_SINGLELINE);

    y = 92;
    if (g_app.rules.empty()) {
        SetTextColor(mem, CLR_TEXT_MUTED);
        RECT empty = { half + 24, y, rc.right - 8, y + 24 };
        DrawTextW(mem, L"\x8FD8\x6CA1\x6709\x89C4\x5219\x3002\x9ED8\x8BA4\x8BB0\x5F55\x5168\x90E8\x4E8B\x4EF6\x3002", -1, &empty, DT_LEFT | DT_SINGLELINE);
    } else {
        for (auto& r : g_app.rules) {
            RECT item = { half + 24, y, rc.right - 8, y + 60 };
            FillRect(mem, &item, g_app.brush_bg);
            SelectObject(mem, g_app.font_mono);
            SetTextColor(mem, CLR_TEXT_DIM);
            RECT idr = { half + 32, y + 4, rc.right - 16, y + 20 };
            DrawTextW(mem, std::wstring(r.id.begin(), r.id.end()).c_str(), -1, &idr, DT_LEFT | DT_SINGLELINE);
            SelectObject(mem, g_app.font_normal);
            SetTextColor(mem, CLR_TEXT);
            std::wstring inc_str;
            for (auto& g : r.include_globs) { if (!inc_str.empty()) inc_str += L", "; inc_str += std::wstring(g.begin(), g.end()); }
            RECT incr = { half + 32, y + 22, rc.right - 16, y + 38 };
            DrawTextW(mem, (L"include: " + inc_str).c_str(), -1, &incr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            std::wstring exc_str;
            for (auto& g : r.exclude_globs) { if (!exc_str.empty()) exc_str += L", "; exc_str += std::wstring(g.begin(), g.end()); }
            RECT excr = { half + 32, y + 40, rc.right - 16, y + 56 };
            DrawTextW(mem, (L"exclude: " + exc_str).c_str(), -1, &excr, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            y += 64;
        }
    }

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    DeleteObject(bmp); DeleteDC(mem);
    EndPaint(hwnd, &ps);
}
