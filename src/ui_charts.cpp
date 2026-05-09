#include "app.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

void charts_draw_line_chart(HDC hdc, RECT* rect, const OverviewStats* stats) {
    FillRect(hdc, rect, g_app.brush_panel);
    HPEN bp = CreatePen(PS_SOLID, 1, CLR_BORDER);
    SelectObject(hdc, bp);
    HBRUSH old = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, rect->left, rect->top, rect->right, rect->bottom);
    SelectObject(hdc, old); DeleteObject(bp);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_TEXT_DIM);
    SelectObject(hdc, g_app.font_normal);
    RECT title = { rect->left + 8, rect->top + 4, rect->right, rect->top + 20 };
    const wchar_t* line_title = L"\x4E8B\x4EF6\x901F\x7387\x20\x28\x6309\x5206\x949F\x29";
    DrawTextW(hdc, line_title, -1, &title, DT_LEFT | DT_SINGLELINE);

    if (!stats || stats->per_minute.size() < 2) {
        SetTextColor(hdc, CLR_TEXT_MUTED);
        RECT nd = { rect->left, rect->top + 80, rect->right, rect->top + 100 };
        const wchar_t* no_data = L"\x6682\x65E0\x6570\x636E";
        DrawTextW(hdc, no_data, -1, &nd, DT_CENTER | DT_SINGLELINE);
        return;
    }

    int pl = 48, pr = 16, pt = 28, pb = 32;
    int cl = rect->left + pl, cr = rect->right - pr, ct = rect->top + pt, cb = rect->bottom - pb;
    int cw = cr - cl, ch = cb - ct;
    if (cw <= 0 || ch <= 0) return;

    uint64_t max_val = 0;
    for (auto& pm : stats->per_minute) if (pm.count > max_val) max_val = pm.count;
    if (max_val == 0) max_val = 1;

    HPEN gp = CreatePen(PS_SOLID, 1, CLR_BORDER);
    SelectObject(hdc, gp);
    for (int i = 0; i <= 4; i++) {
        int y = cb - (i * ch / 4);
        MoveToEx(hdc, cl, y, nullptr); LineTo(hdc, cr, y);
    }
    DeleteObject(gp);

    int n = (int)stats->per_minute.size();
    int sx = cw / (n - 1);
    if (sx < 1) sx = 1;

    std::vector<POINT> pts(n);
    for (int i = 0; i < n; i++) {
        pts[i].x = cl + i * sx;
        pts[i].y = cb - (int)((double)stats->per_minute[i].count * ch / max_val);
    }

    HPEN lp = CreatePen(PS_SOLID, 2, CLR_ACCENT);
    SelectObject(hdc, lp);
    Polyline(hdc, pts.data(), n);
    DeleteObject(lp);

    for (int i = 0; i < n - 1; i++) {
        HDC adc = CreateCompatibleDC(hdc);
        HBITMAP abmp = CreateCompatibleBitmap(hdc, cw, ch);
        SelectObject(adc, abmp);
        RECT full = { 0, 0, cw, ch };
        FillRect(adc, &full, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        HBRUSH fb = CreateSolidBrush(RGB(0x22, 0xC5, 0x5E));
        SelectObject(adc, fb);
        POINT tri[4] = { {pts[i].x - cl, ch}, {pts[i].x - cl, pts[i].y - ct}, {pts[i + 1].x - cl, pts[i + 1].y - ct}, {pts[i + 1].x - cl, ch} };
        Polygon(adc, tri, 4);
        DeleteObject(fb);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 30, 0 };
        AlphaBlend(hdc, pts[i].x, ct, pts[i + 1].x - pts[i].x + 1, ch, adc, pts[i].x - cl, 0, pts[i + 1].x - pts[i].x + 1, ch, bf);
        DeleteObject(abmp); DeleteDC(adc);
    }

    SetTextColor(hdc, CLR_TEXT_MUTED);
    for (int i = 0; i <= 4; i++) {
        int y = cb - (i * ch / 4);
        wchar_t label[16];
        _snwprintf_s(label, 16, _TRUNCATE, L"%llu", (unsigned long long)(max_val * i / 4));
        RECT lr = { rect->left, y - 8, cl - 4, y + 8 };
        DrawTextW(hdc, label, -1, &lr, DT_RIGHT | DT_SINGLELINE | DT_VCENTER);
    }
}

void charts_draw_pie_chart(HDC hdc, RECT* rect, const OverviewStats* stats) {
    FillRect(hdc, rect, g_app.brush_panel);
    HPEN bp = CreatePen(PS_SOLID, 1, CLR_BORDER);
    SelectObject(hdc, bp);
    HBRUSH old2 = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Rectangle(hdc, rect->left, rect->top, rect->right, rect->bottom);
    SelectObject(hdc, old2); DeleteObject(bp);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, CLR_TEXT_DIM);
    SelectObject(hdc, g_app.font_normal);
    RECT title2 = { rect->left + 8, rect->top + 4, rect->right, rect->top + 20 };
    const wchar_t* pie_title = L"\x7C7B\x578B\x5206\x5E03";
    DrawTextW(hdc, pie_title, -1, &title2, DT_LEFT | DT_SINGLELINE);

    if (!stats || stats->total == 0 || stats->per_type.empty()) {
        SetTextColor(hdc, CLR_TEXT_MUTED);
        RECT nd2 = { rect->left, rect->top + 80, rect->right, rect->top + 100 };
        const wchar_t* no_data2 = L"\x6682\x65E0\x6570\x636E";
        DrawTextW(hdc, no_data2, -1, &nd2, DT_CENTER | DT_SINGLELINE);
        return;
    }

    COLORREF colors[] = { CLR_ACCENT, CLR_AMBER, CLR_RED, CLR_INDIGO };
    const wchar_t* labels[] = { L"\x521B\x5EFA", L"\x4FEE\x6539", L"\x5220\x9664", L"\x91CD\x547D\x540D" };

    int cx = (rect->left + rect->right) / 2;
    int cy = (rect->top + rect->bottom) / 2 + 10;
    int or2 = (rect->right - rect->left < rect->bottom - rect->top ? rect->right - rect->left : rect->bottom - rect->top) / 2 - 30;
    int ir = or2 * 45 / 100;
    if (or2 <= 0) return;

    double start_angle = 0;
    for (auto& pt : stats->per_type) {
        double sweep = (double)pt.count / (double)stats->total * 360.0;
        if (sweep < 0.5) { start_angle += sweep; continue; }
        HBRUSH sb = CreateSolidBrush(colors[static_cast<int>(pt.type) % 4]);
        SelectObject(hdc, sb);
        SelectObject(hdc, GetStockObject(NULL_PEN));
        BeginPath(hdc);
        MoveToEx(hdc, cx + (int)(or2 * cos(start_angle * M_PI / 180.0)), cy - (int)(or2 * sin(start_angle * M_PI / 180.0)), nullptr);
        AngleArc(hdc, cx, cy, or2, (float)start_angle, (float)sweep);
        AngleArc(hdc, cx, cy, ir, (float)(start_angle + sweep), (float)(-sweep));
        CloseFigure(hdc);
        EndPath(hdc);
        FillPath(hdc);
        DeleteObject(sb);
        start_angle += sweep;
    }

    int ly = rect->bottom - 20 - (int)stats->per_type.size() * 20;
    for (auto& pt : stats->per_type) {
        RECT cb2 = { rect->left + 8, ly, rect->left + 20, ly + 14 };
        HBRUSH cb = CreateSolidBrush(colors[static_cast<int>(pt.type) % 4]);
        FillRect(hdc, &cb2, cb); DeleteObject(cb);
        wchar_t lbl[64];
        _snwprintf_s(lbl, 64, _TRUNCATE, L"%s: %llu", labels[static_cast<int>(pt.type) % 4], (unsigned long long)pt.count);
        SetTextColor(hdc, CLR_TEXT_DIM);
        RECT lr = { rect->left + 24, ly - 2, rect->right - 8, ly + 16 };
        DrawTextW(hdc, lbl, -1, &lr, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
        ly += 20;
    }
}
