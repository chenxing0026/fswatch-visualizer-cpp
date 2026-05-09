#include "app.h"

LRESULT CALLBACK ui_main_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            ui_tabs_create(hwnd, g_app.hinst);
            return 0;
        case WM_SIZE:
            ui_tabs_resize(hwnd);
            return 0;
        case WM_PAINT: {
            if (g_app.current_tab == 0) ui_dashboard_paint(g_app.hwnd_children[0]);
            else if (g_app.current_tab == 1) ui_events_paint(g_app.hwnd_children[1]);
            else if (g_app.current_tab == 2) ui_watchconfig_paint(g_app.hwnd_children[2]);
            else if (g_app.current_tab == 3) ui_settings_paint(g_app.hwnd_children[3]);
            return 0;
        }
        case WM_APP_FS_EVENTS: {
            auto* events = reinterpret_cast<std::vector<FsEventRecord>*>(lp);
            {
                std::lock_guard<std::mutex> lk(g_app.live_events_mutex);
                for (auto& e : *events) {
                    g_app.live_events.insert(g_app.live_events.begin(), std::move(e));
                }
                if (g_app.live_events.size() > 500) g_app.live_events.resize(500);
            }
            delete events;
            InvalidateRect(g_app.hwnd_children[0], nullptr, TRUE);
            return 0;
        }
        case WM_APP_WATCHER_ERROR: {
            auto* err = reinterpret_cast<std::wstring*>(lp);
            g_app.last_error = *err;
            delete err;
            InvalidateRect(g_app.hwnd_topbar, nullptr, TRUE);
            return 0;
        }
        case WM_COMMAND:
            switch (LOWORD(wp)) {
                case IDC_BTN_START:
                    if (g_app.watcher.is_running()) {
                        g_app.watcher.stop();
                    } else {
                        g_app.watcher.start(&g_app.db, g_app.watched_paths, g_app.rules, g_app.settings, hwnd);
                    }
                    InvalidateRect(g_app.hwnd_topbar, nullptr, TRUE);
                    return 0;
                case IDC_BTN_CLEAR: {
                    std::lock_guard<std::mutex> lk(g_app.live_events_mutex);
                    g_app.live_events.clear();
                    InvalidateRect(g_app.hwnd_children[0], nullptr, TRUE);
                    return 0;
                }
                case IDC_BTN_WIN_5M: case IDC_BTN_WIN_1H: case IDC_BTN_WIN_24H: {
                    InvalidateRect(g_app.hwnd_children[0], nullptr, TRUE);
                    return 0;
                }
            }
            return 0;
        case WM_DESTROY:
            g_app.watcher.stop();
            g_app.db.close();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
