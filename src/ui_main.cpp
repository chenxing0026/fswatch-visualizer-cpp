#include "app.h"

static LRESULT CALLBACK sidebar_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    static const wchar_t* labels[] = { L"\x603B\x89C8", L"\x4E8B\x4EF6", L"\x76D1\x63A7", L"\x8BBE\x7F6E" };
    static int active = 0;

    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            SelectObject(mem, bmp);
            FillRect(mem, &rc, g_app.brush_bg);

            SelectObject(mem, g_app.font_bold);
            SetBkMode(mem, TRANSPARENT);
            SetTextColor(mem, CLR_TEXT);
            RECT brand = { 16, 16, SIDEBAR_WIDTH - 16, 40 };
            DrawTextW(mem, L"FSWatch", -1, &brand, DT_LEFT | DT_SINGLELINE);
            SelectObject(mem, g_app.font_normal);
            SetTextColor(mem, CLR_TEXT_DIM);
            RECT sub = { 16, 40, SIDEBAR_WIDTH - 16, 60 };
            DrawTextW(mem, L"\x5B9E\x65F6\x6587\x4EF6\x53D8\x52A8\x76D1\x63A7", -1, &sub, DT_LEFT | DT_SINGLELINE);

            int y = 80;
            for (int i = 0; i < 4; i++) {
                RECT item = { 8, y, SIDEBAR_WIDTH - 8, y + 40 };
                if (i == active) {
                    FillRect(mem, &item, g_app.brush_panel);
                    HPEN pen = CreatePen(PS_SOLID, 1, CLR_BORDER);
                    SelectObject(mem, pen);
                    HBRUSH old = (HBRUSH)SelectObject(mem, GetStockObject(NULL_BRUSH));
                    Rectangle(mem, item.left, item.top, item.right, item.bottom);
                    SelectObject(mem, old);
                    DeleteObject(pen);
                }
                SetTextColor(mem, i == active ? CLR_TEXT : CLR_TEXT_DIM);
                RECT text = { 16, y + 8, SIDEBAR_WIDTH - 16, y + 32 };
                DrawTextW(mem, labels[i], -1, &text, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
                y += 44;
            }

            RECT tip = { 16, rc.bottom - 80, SIDEBAR_WIDTH - 16, rc.bottom - 16 };
            FillRect(mem, &tip, g_app.brush_panel);
            SetTextColor(mem, CLR_TEXT_DIM);
            RECT tip_text = { 24, rc.bottom - 72, SIDEBAR_WIDTH - 24, rc.bottom - 24 };
            DrawTextW(mem, L"\x5EFA\x8BAE\x5148\x5728\x201C\x76D1\x63A7\x201D\x9875\x6DFB\x52A0\x76EE\x5F55\xFF0C\x518D\x5F00\x59CB\x76D1\x542C\x3002", -1, &tip_text, DT_LEFT | DT_WORDBREAK);

            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
            DeleteObject(bmp); DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_LBUTTONUP: {
            int y = HIWORD(lp);
            int idx = (y - 80) / 44;
            if (idx >= 0 && idx < 4) {
                active = idx;
                ui_tabs_switch(idx);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK topbar_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            SelectObject(mem, bmp);
            FillRect(mem, &rc, g_app.brush_bg);

            SelectObject(mem, g_app.font_normal);
            SetBkMode(mem, TRANSPARENT);

            RECT pill = { 16, 16, 120, 40 };
            COLORREF pill_bg, pill_text;
            const wchar_t* status_text;
            if (g_app.watcher.is_running()) {
                pill_bg = RGB(0x06, 0x4E, 0x3B); pill_text = RGB(0x6E, 0xE7, 0xB7); status_text = L"\x76D1\x542C\x4E2D";
            } else {
                pill_bg = CLR_BG_PANEL; pill_text = CLR_TEXT; status_text = L"\x672A\x542F\x52A8";
            }
            HBRUSH pill_brush = CreateSolidBrush(pill_bg);
            FillRect(mem, &pill, pill_brush);
            DeleteObject(pill_brush);
            SetTextColor(mem, pill_text);
            DrawTextW(mem, status_text, -1, &pill, DT_CENTER | DT_SINGLELINE | DT_VCENTER);

            SetTextColor(mem, CLR_TEXT_DIM);
            int enabled = 0;
            for (auto& p : g_app.watched_paths) if (p.enabled) enabled++;
            wchar_t count_text[64];
            _snwprintf_s(count_text, 64, _TRUNCATE, L"\x5DF2\x542F\x7528\x76EE\x5F55\xFF1A%d", enabled);
            RECT count_rc = { 130, 16, 300, 40 };
            DrawTextW(mem, count_text, -1, &count_rc, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

            if (!g_app.last_error.empty()) {
                RECT err_rc = { 310, 12, rc.right - 8, 44 };
                HBRUSH err_bg = CreateSolidBrush(CLR_RED_DIM);
                FillRect(mem, &err_rc, err_bg);
                DeleteObject(err_bg);
                SetTextColor(mem, CLR_RED);
                RECT err_text = { 320, 16, rc.right - 16, 40 };
                DrawTextW(mem, g_app.last_error.c_str(), -1, &err_text, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
            }

            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
            DeleteObject(bmp); DeleteDC(mem);
            EndPaint(hwnd, &ps);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

ATOM ui_register_class(HINSTANCE hinst) {
    WNDCLASSEXW wc = { sizeof(wc) };
    wc.hInstance = hinst;
    wc.lpfnWndProc = ui_main_proc;
    wc.lpszClassName = APP_CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG_DARK);
    RegisterClassExW(&wc);

    WNDCLASSEXW wcs = { sizeof(wcs) };
    wcs.hInstance = hinst;
    wcs.lpfnWndProc = sidebar_proc;
    wcs.lpszClassName = L"FSWSidebar";
    wcs.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wcs);

    WNDCLASSEXW wct = { sizeof(wct) };
    wct.hInstance = hinst;
    wct.lpfnWndProc = topbar_proc;
    wct.lpszClassName = L"FSWTopbar";
    wct.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wct);

    WNDCLASSEXW wcp = { sizeof(wcp) };
    wcp.hInstance = hinst;
    wcp.lpfnWndProc = DefWindowProcW;
    wcp.lpszClassName = L"FSWPanel";
    wcp.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wcp);

    return 1;
}

HWND ui_create_main_window(HINSTANCE hinst) {
    g_app.brush_bg = CreateSolidBrush(CLR_BG_DARK);
    g_app.brush_panel = CreateSolidBrush(CLR_BG_PANEL);
    g_app.brush_input = CreateSolidBrush(CLR_BG_INPUT);
    g_app.pen_border = CreatePen(PS_SOLID, 1, CLR_BORDER);
    g_app.font_normal = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.font_bold = CreateFontW(-14, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.font_mono = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Consolas");
    g_app.font_large = CreateFontW(-20, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    g_app.font_xlarge = CreateFontW(-28, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

    HWND hwnd = CreateWindowExW(0, APP_CLASS_NAME, L"FSWatch Visualizer",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800,
        nullptr, nullptr, hinst, nullptr);

    BOOL dark = TRUE;
    DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));
    return hwnd;
}

void ui_tabs_switch(int index) {
    for (int i = 0; i < 4; i++) ShowWindow(g_app.hwnd_children[i], i == index ? SW_SHOW : SW_HIDE);
    g_app.current_tab = index;
    InvalidateRect(g_app.hwnd_children[index], nullptr, TRUE);
}
