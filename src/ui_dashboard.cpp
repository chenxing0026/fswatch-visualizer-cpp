#include "app.h"

static int time_window = 1;

HWND ui_dashboard_create(HWND parent, HINSTANCE hinst) {
    return CreateWindowExW(0, L"FSWPanel", L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, parent, nullptr, hinst, nullptr);
}

void ui_dashboard_resize(HWND hwnd) { InvalidateRect(hwnd, nullptr, TRUE); }
void ui_dashboard_refresh(HWND hwnd) {
    int mins[] = { 5, 60, 1440 };
    auto now = time_now_iso();
    auto start = time_subtract_minutes(now, mins[time_window]);
    g_app.overview = g_app.db.get_overview(start);
    InvalidateRect(hwnd, nullptr, TRUE);
}

static void draw_stat_cards(HDC hdc, RECT* rc) {
    int card_w = (rc->right - rc->left - 32) / 3;
    int enabled = 0;
    for (auto& p : g_app.watched_paths) if (p.enabled) enabled++;

    struct { const wchar_t* label; const wchar_t* hint; std::wstring value; } cards[3] = {
        { L"\x8FD1\x7A97\x53E3\x4E8B\x4EF6\x603B\x6570", time_window == 0 ? L"\x7A97\x53E3\xFF1A" L"5m" : time_window == 1 ? L"\x7A97\x53E3\xFF1A" L"1h" : L"\x7A97\x53E3\xFF1A" L"24h", std::to_wstring(g_app.overview.total) },
        { L"\x5DF2\x542F\x7528\x76D1\x542C\x76EE\x5F55", L"\x4EC5\x8BA1\x7B97" L" enabled=true", std::to_wstring(enabled) },
        { L"\x5B9E\x65F6\x7F13\x5B58\x6761\x6570", L"\x7528\x4E8E\x5FEB\x901F\x6D4F\x89C8\x6700\x65B0\x4E8B\x4EF6", std::to_wstring(g_app.live_events.size()) },
    };

    for (int i = 0; i < 3; i++) {
        RECT card = { rc->left + i * (card_w + 16), rc->top, rc->left + i * (card_w + 16) + card_w, rc->top + 100 };
        FillRect(hdc, &card, g_app.brush_panel);
        HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
        SelectObject(hdc, pen);
        HBRUSH old = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
        Rectangle(hdc, card.left, card.top, card.right, card.bottom);
        SelectObject(hdc, old); DeleteObject(pen);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, CLR_TEXT_DIM);
        SelectObject(hdc, g_app.font_normal);
        RECT lr = { card.left + 16, card.top + 12, card.right - 16, card.top + 32 };
        DrawTextW(hdc, cards[i].label, -1, &lr, DT_LEFT | DT_SINGLELINE);
        SetTextColor(hdc, CLR_TEXT);
        SelectObject(hdc, g_app.font_xlarge);
        RECT vr = { card.left + 16, card.top + 36, card.right - 16, card.top + 72 };
        DrawTextW(hdc, cards[i].value.c_str(), -1, &vr, DT_LEFT | DT_SINGLELINE);
        SetTextColor(hdc, CLR_TEXT_MUTED);
        SelectObject(hdc, g_app.font_normal);
        RECT hr = { card.left + 16, card.top + 74, card.right - 16, card.top + 92 };
        DrawTextW(hdc, cards[i].hint, -1, &hr, DT_LEFT | DT_SINGLELINE);
    }
}

static void draw_event_table(HDC hdc, RECT* rc, const std::vector<FsEventRecord>& events) {
    FillRect(hdc, rc, g_app.brush_panel);
    int col_w[] = { 180, 80, 300, 80, 80 };
    const wchar_t* headers[] = { L"\x65F6\x95F4", L"\x7C7B\x578B", L"\x8DEF\x5F84", L"\x5927\x5C0F", L"\x53D8\x5316" };
    int x = rc->left + 4, y = rc->top + 4;
    SelectObject(hdc, g_app.font_normal);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_TEXT_DIM);
    for (int i = 0; i < 5; i++) { RECT r = { x, y, x + col_w[i], y + 24 }; DrawTextW(hdc, headers[i], -1, &r, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[i]; }
    HPEN lp = CreatePen(PS_SOLID, 1, CLR_BORDER); SelectObject(hdc, lp);
    MoveToEx(hdc, rc->left + 4, y + 26, nullptr); LineTo(hdc, rc->right - 4, y + 26); DeleteObject(lp);

    y += 30;
    int max_rows = (rc->bottom - y - 4) / 24;
    if (max_rows > (int)events.size()) max_rows = (int)events.size();

    for (int row = 0; row < max_rows; row++) {
        auto& e = events[row];
        x = rc->left + 4;
        if (e.important) { RECT imp = { rc->left + 2, y, rc->right - 2, y + 24 }; HBRUSH ib = CreateSolidBrush(RGB(0x3B, 0x0A, 0x0A)); FillRect(hdc, &imp, ib); DeleteObject(ib); }

        wchar_t ts[32]; MultiByteToWideChar(CP_UTF8, 0, e.occurred_at.c_str(), -1, ts, 32);
        for (int i = 0; ts[i]; i++) if (ts[i] == L'T') { ts[i] = L' '; break; }
        ts[19] = 0;
        SetTextColor(hdc, CLR_TEXT_DIM);
        RECT tr = { x, y, x + col_w[0], y + 24 }; DrawTextW(hdc, ts, -1, &tr, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[0];

        COLORREF tc; wchar_t tl[16];
        switch (e.event_type) { case EventType::Create: tc = CLR_ACCENT; wcsncpy_s(tl, L"\x521B\x5EFA", 16); break; case EventType::Delete: tc = CLR_RED; wcsncpy_s(tl, L"\x5220\x9664", 16); break; case EventType::Rename: tc = CLR_INDIGO; wcsncpy_s(tl, L"\x91CD\x547D\x540D", 16); break; default: tc = CLR_AMBER; wcsncpy_s(tl, L"\x4FEE\x6539", 16); break; }
        SetTextColor(hdc, tc);
        RECT tpr = { x, y, x + col_w[1], y + 24 }; DrawTextW(hdc, tl, -1, &tpr, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[1];

        auto sp = format_short_path(e.full_path);
        SetTextColor(hdc, CLR_TEXT); SelectObject(hdc, g_app.font_mono);
        RECT pr = { x, y, x + col_w[2], y + 24 }; DrawTextW(hdc, sp.c_str(), -1, &pr, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        SelectObject(hdc, g_app.font_normal); x += col_w[2];

        auto sz = format_bytes(e.size_after);
        SetTextColor(hdc, CLR_TEXT_DIM);
        RECT sr = { x, y, x + col_w[3], y + 24 }; DrawTextW(hdc, sz.c_str(), -1, &sr, DT_LEFT | DT_SINGLELINE | DT_VCENTER); x += col_w[3];

        int64_t delta = derive_delta(e);
        wchar_t ds[32];
        if (delta > 0) { _snwprintf_s(ds, 32, _TRUNCATE, L"+%lld", delta); SetTextColor(hdc, CLR_ACCENT); }
        else if (delta < 0) { _snwprintf_s(ds, 32, _TRUNCATE, L"%lld", delta); SetTextColor(hdc, CLR_RED); }
        else { wcsncpy_s(ds, L"-", 32); SetTextColor(hdc, CLR_TEXT_MUTED); }
        RECT dr = { x, y, x + col_w[4], y + 24 }; DrawTextW(hdc, ds, -1, &dr, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
        y += 24;
    }
}

void ui_dashboard_paint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc; GetClientRect(hwnd, &rc);
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    SelectObject(mem, bmp);
    FillRect(mem, &rc, g_app.brush_bg);

    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, CLR_TEXT);
    SelectObject(mem, g_app.font_bold);
    RECT title = { 0, 0, 400, 28 };
    DrawTextW(mem, L"\x76D1\x63A7\x603B\x89C8", -1, &title, DT_LEFT | DT_SINGLELINE);
    SelectObject(mem, g_app.font_normal);
    SetTextColor(mem, CLR_TEXT_DIM);
    RECT sub = { 0, 28, 400, 48 };
    DrawTextW(mem, L"\x5B9E\x65F6\x4E8B\x4EF6\x6D41 + \x7EDF\x8BA1\x8D8B\x52BF", -1, &sub, DT_LEFT | DT_SINGLELINE);

    RECT cards_rc = { 0, 56, rc.right, 156 };
    draw_stat_cards(mem, &cards_rc);

    RECT cl = { 0, 170, rc.right * 2 / 3, 420 };
    RECT cp = { rc.right * 2 / 3 + 16, 170, rc.right, 420 };
    charts_draw_line_chart(mem, &cl, &g_app.overview);
    charts_draw_pie_chart(mem, &cp, &g_app.overview);

    SelectObject(mem, g_app.font_bold);
    SetTextColor(mem, CLR_TEXT);
    RECT eh = { 0, 430, rc.right, 454 };
    DrawTextW(mem, L"\x6700\x8FD1\x4E8B\x4EF6\xFF08\x5B9E\x65F6\xFF09", -1, &eh, DT_LEFT | DT_SINGLELINE);

    std::vector<FsEventRecord> snapshot;
    { std::lock_guard<std::mutex> lk(g_app.live_events_mutex); snapshot = g_app.live_events; }
    RECT table = { 0, 460, rc.right, rc.bottom };
    draw_event_table(mem, &table, snapshot);

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    DeleteObject(bmp); DeleteDC(mem);
    EndPaint(hwnd, &ps);
}
