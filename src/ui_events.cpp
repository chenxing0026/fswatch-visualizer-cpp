#include "app.h"

static ListEventsResult current_result;

HWND ui_events_create(HWND parent, HINSTANCE hinst) {
    return CreateWindowExW(0, L"FSWPanel", L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, parent, nullptr, hinst, nullptr);
}
void ui_events_resize(HWND hwnd) { InvalidateRect(hwnd, nullptr, TRUE); }
void ui_events_refresh(HWND hwnd) {
    ListEventsQuery q; q.limit = 200; q.sort_desc = true;
    current_result = g_app.db.list_events(q);
    InvalidateRect(hwnd, nullptr, TRUE);
}

void ui_events_paint(HWND hwnd) {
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
    DrawTextW(mem, L"\x4E8B\x4EF6\x6D4F\x89C8", -1, &title, DT_LEFT | DT_SINGLELINE);
    SelectObject(mem, g_app.font_normal);
    SetTextColor(mem, CLR_TEXT_DIM);
    RECT sub = { 0, 28, 400, 48 };
    DrawTextW(mem, L"\x5386\x53F2\x68C0\x7D22\x3001\x7B5B\x9009\x4E0E\x5BFC\x51FA", -1, &sub, DT_LEFT | DT_SINGLELINE);

    wchar_t total[64];
    _snwprintf_s(total, 64, _TRUNCATE, L"\x5171 %d \x6761\x7ED3\x679C", (int)current_result.items.size());
    SetTextColor(mem, CLR_TEXT_DIM);
    RECT tr = { rc.right - 200, 4, rc.right - 8, 24 };
    DrawTextW(mem, total, -1, &tr, DT_RIGHT | DT_SINGLELINE);

    int col_w[] = { 180, 80, 350, 80, 80 };
    const wchar_t* headers[] = { L"\x65F6\x95F4", L"\x7C7B\x578B", L"\x8DEF\x5F84", L"\x5927\x5C0F", L"\x53D8\x5316" };
    int x = 4, y = 56;
    SetTextColor(mem, CLR_TEXT_DIM);
    for (int i = 0; i < 5; i++) { RECT r = { x, y, x + col_w[i], y + 24 }; DrawTextW(mem, headers[i], -1, &r, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[i]; }
    HPEN lp = CreatePen(PS_SOLID, 1, CLR_BORDER); SelectObject(mem, lp);
    MoveToEx(mem, 4, y + 26, nullptr); LineTo(mem, rc.right - 4, y + 26); DeleteObject(lp);

    y += 30;
    int max_rows = (rc.bottom - y - 4) / 24;
    if (max_rows > (int)current_result.items.size()) max_rows = (int)current_result.items.size();

    for (int row = 0; row < max_rows; row++) {
        auto& e = current_result.items[row];
        x = 4;
        wchar_t ts[32]; MultiByteToWideChar(CP_UTF8, 0, e.occurred_at.c_str(), -1, ts, 32);
        for (int i = 0; ts[i]; i++) if (ts[i] == L'T') { ts[i] = L' '; break; }
        ts[19] = 0;
        SetTextColor(mem, CLR_TEXT_DIM);
        RECT tr2 = { x, y, x + col_w[0], y + 24 }; DrawTextW(mem, ts, -1, &tr2, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[0];

        COLORREF tc; wchar_t tl[16];
        switch (e.event_type) { case EventType::Create: tc = CLR_ACCENT; wcsncpy_s(tl, L"\x521B\x5EFA", 16); break; case EventType::Delete: tc = CLR_RED; wcsncpy_s(tl, L"\x5220\x9664", 16); break; case EventType::Rename: tc = CLR_INDIGO; wcsncpy_s(tl, L"\x91CD\x547D\x540D", 16); break; default: tc = CLR_AMBER; wcsncpy_s(tl, L"\x4FEE\x6539", 16); break; }
        SetTextColor(mem, tc);
        RECT tpr = { x, y, x + col_w[1], y + 24 }; DrawTextW(mem, tl, -1, &tpr, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[1];

        auto sp = format_short_path(e.full_path);
        SetTextColor(mem, CLR_TEXT); SelectObject(mem, g_app.font_mono);
        RECT pr = { x, y, x + col_w[2], y + 24 }; DrawTextW(mem, sp.c_str(), -1, &pr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        SelectObject(mem, g_app.font_normal); x += col_w[2];

        auto sz = format_bytes(e.size_after);
        SetTextColor(mem, CLR_TEXT_DIM);
        RECT sr = { x, y, x + col_w[3], y + 24 }; DrawTextW(mem, sz.c_str(), -1, &sr, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[3];

        int64_t delta = derive_delta(e);
        wchar_t ds[32];
        if (delta > 0) { _snwprintf_s(ds, 32, _TRUNCATE, L"+%lld", delta); SetTextColor(mem, CLR_ACCENT); }
        else if (delta < 0) { _snwprintf_s(ds, 32, _TRUNCATE, L"%lld", delta); SetTextColor(mem, CLR_RED); }
        else { wcsncpy_s(ds, L"-", 32); SetTextColor(mem, CLR_TEXT_MUTED); }
        RECT dr = { x, y, x + col_w[4], y + 24 }; DrawTextW(mem, ds, -1, &dr, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
        y += 24;
    }

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    DeleteObject(bmp); DeleteDC(mem);
    EndPaint(hwnd, &ps);
}
