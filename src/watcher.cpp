#include "watcher.h"
#include "utils.h"
#include <shlwapi.h>
#include <cstdio>

Watcher::~Watcher() { stop(); }

bool Watcher::start(Database* db, const std::vector<WatchedPath>& paths,
                    const std::vector<WatchRule>& rules, const AppSettings& settings,
                    HWND notify_hwnd) {
    if (paths.empty()) return false;
    db_ = db;
    paths_ = paths;
    rules_ = rules;
    settings_ = settings;
    notify_hwnd_ = notify_hwnd;
    stop_event_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    running_ = true;
    thread_ = std::thread(&Watcher::thread_proc, this);
    return true;
}

void Watcher::stop() {
    if (!running_) return;
    SetEvent(stop_event_);
    if (thread_.joinable()) thread_.join();
    if (stop_event_) { CloseHandle(stop_event_); stop_event_ = nullptr; }
    running_ = false;
}

static EventType map_action(DWORD action) {
    switch (action) {
        case FILE_ACTION_ADDED: return EventType::Create;
        case FILE_ACTION_REMOVED: return EventType::Delete;
        case FILE_ACTION_RENAMED_NEW_NAME: return EventType::Rename;
        default: return EventType::Modify;
    }
}

void Watcher::thread_proc() {
    std::vector<FsEventRecord> buffer;
    buffer.reserve(1000);
    int flush_count = 0;

    struct DirWatch {
        HANDLE handle = INVALID_HANDLE_VALUE;
        OVERLAPPED overlapped = {};
        BYTE notify_buf[4096] = {};
        std::string path_id;
        std::wstring path;
        bool recursive = true;
    };

    std::vector<DirWatch> watches(paths_.size());
    for (size_t i = 0; i < paths_.size(); i++) {
        watches[i].path_id = paths_[i].id;
        watches[i].path = paths_[i].path;
        watches[i].recursive = paths_[i].recursive;
        watches[i].handle = CreateFileW(
            paths_[i].path.c_str(), FILE_LIST_DIRECTORY,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);
        if (watches[i].handle == INVALID_HANDLE_VALUE) continue;
        watches[i].overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
        ReadDirectoryChangesW(watches[i].handle, watches[i].notify_buf, 4096,
            watches[i].recursive,
            FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE,
            nullptr, &watches[i].overlapped, nullptr);
    }

    DWORD wait_ms = static_cast<DWORD>(settings_.batch_interval_ms);
    if (wait_ms < 50) wait_ms = 50;

    while (WaitForSingleObject(stop_event_, 0) != WAIT_OBJECT_0) {
        std::vector<HANDLE> events;
        for (auto& w : watches) {
            if (w.handle != INVALID_HANDLE_VALUE) events.push_back(w.overlapped.hEvent);
        }
        if (events.empty()) { Sleep(wait_ms); continue; }

        DWORD result = WaitForMultipleObjects(static_cast<DWORD>(events.size()), events.data(), FALSE, wait_ms);

        if (result >= WAIT_OBJECT_0 && result < WAIT_OBJECT_0 + events.size()) {
            int idx = result - WAIT_OBJECT_0;
            DWORD bytes = 0;
            GetOverlappedResult(watches[idx].handle, &watches[idx].overlapped, &bytes, FALSE);

            if (bytes > 0) {
                auto* fni = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(watches[idx].notify_buf);
                while (true) {
                    if (fni->Action != 0) {
                        EventType et = map_action(fni->Action);
                        std::wstring full_path = watches[idx].path + L"\\" + std::wstring(fni->FileName, fni->FileNameLength / sizeof(WCHAR));

                        FsEventRecord rec;
                        rec.id = uuid_gen();
                        rec.occurred_at = time_now_iso();
                        rec.event_type = et;
                        rec.full_path = full_path;
                        rec.base_path_id = watches[idx].path_id;

                        WIN32_FILE_ATTRIBUTE_DATA fad;
                        if (GetFileAttributesExW(full_path.c_str(), GetFileExInfoStandard, &fad)) {
                            LARGE_INTEGER li;
                            li.HighPart = fad.nFileSizeHigh;
                            li.LowPart = fad.nFileSizeLow;
                            rec.size_after = li.QuadPart;
                        }

                        bool important = false;
                        for (auto& g : settings_.important_globs) {
                            wchar_t wpat[256];
                            MultiByteToWideChar(CP_UTF8, 0, g.c_str(), -1, wpat, 256);
                            if (PathMatchSpecW(full_path.c_str(), wpat)) { important = true; break; }
                        }
                        rec.important = important;

                        buffer.push_back(std::move(rec));
                        if (buffer.size() >= 1000) goto flush;
                    }
                    if (fni->NextEntryOffset == 0) break;
                    fni = reinterpret_cast<FILE_NOTIFY_INFORMATION*>(reinterpret_cast<BYTE*>(fni) + fni->NextEntryOffset);
                }
            }

            if (watches[idx].handle != INVALID_HANDLE_VALUE) {
                watches[idx].overlapped.Offset = 0;
                watches[idx].overlapped.OffsetHigh = 0;
                ReadDirectoryChangesW(watches[idx].handle, watches[idx].notify_buf, 4096,
                    watches[idx].recursive,
                    FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE,
                    nullptr, &watches[idx].overlapped, nullptr);
            }
        }

        if (!buffer.empty()) {
            flush_count++;
        flush:
            db_->insert_events(buffer);
            if (flush_count % 10 == 0) {
                auto now = time_now_iso();
                auto cutoff = time_subtract_minutes(now, settings_.retain_days * 24 * 60);
                db_->cleanup_events(settings_, cutoff);
            }

            auto* copy = new std::vector<FsEventRecord>(std::move(buffer));
            PostMessage(notify_hwnd_, WM_APP_FS_EVENTS, 0, reinterpret_cast<LPARAM>(copy));
            buffer.clear();
        }
    }

    for (auto& w : watches) {
        if (w.handle != INVALID_HANDLE_VALUE) {
            CancelIo(w.handle);
            CloseHandle(w.overlapped.hEvent);
            CloseHandle(w.handle);
        }
    }
}
