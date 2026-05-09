#include "app.h"
#include <cstdlib>

AppContext g_app;

int WINAPI wWinMain(HINSTANCE hinst, HINSTANCE, LPWSTR, int show) {
    g_app.hinst = hinst;

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    if (!ui_register_class(hinst)) return 1;

    HWND hwnd = ui_create_main_window(hinst);
    if (!hwnd) return 1;

    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
}
