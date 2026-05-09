#pragma once
#include "models.h"
#include "db.h"
#include <windows.h>
#include <thread>
#include <atomic>
#include <mutex>

#define WM_APP_FS_EVENTS     (WM_APP + 1)
#define WM_APP_WATCHER_ERROR (WM_APP + 2)

class Watcher {
public:
    Watcher() = default;
    ~Watcher();

    bool start(Database* db, const std::vector<WatchedPath>& paths,
               const std::vector<WatchRule>& rules, const AppSettings& settings,
               HWND notify_hwnd);
    void stop();
    bool is_running() const { return running_.load(); }

private:
    void thread_proc();

    Database* db_ = nullptr;
    std::vector<WatchedPath> paths_;
    std::vector<WatchRule> rules_;
    AppSettings settings_;
    HWND notify_hwnd_ = nullptr;

    std::thread thread_;
    std::atomic<bool> running_{false};
    HANDLE stop_event_ = nullptr;
};
