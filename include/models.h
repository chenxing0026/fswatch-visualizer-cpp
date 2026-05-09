#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <cstdint>

enum class EventType { Create, Modify, Delete, Rename };

const char* event_type_str(EventType t);
EventType str_event_type(const char* s);
void event_type_label(EventType t, wchar_t* out, int len);

struct WatchedPath {
    std::string id;
    std::wstring path;
    bool recursive = true;
    bool enabled = true;
    std::string created_at;
};

struct WatchRule {
    std::string id;
    std::vector<std::string> include_globs;
    std::vector<std::string> exclude_globs;
    std::vector<EventType> event_types;
    bool enabled = true;
    std::string created_at;
};

struct FsEventRecord {
    std::string id;
    std::string occurred_at;
    EventType event_type = EventType::Modify;
    std::wstring full_path;
    std::string base_path_id;
    std::string rule_id;
    int64_t size_before = -1;
    int64_t size_after = -1;
    bool important = false;
};

struct ListEventsQuery {
    int limit = 200;
    std::string cursor;
    std::vector<std::string> base_path_ids;
    std::vector<EventType> event_types;
    std::wstring path_contains;
    std::wstring extensions;
    int64_t min_size = -1;
    int64_t max_size = -1;
    std::string start_time;
    std::string end_time;
    bool sort_desc = true;
};

struct ListEventsResult {
    std::vector<FsEventRecord> items;
    std::string next_cursor;
};

struct PerTypeStat { EventType type; uint64_t count; };
struct PerMinuteStat { std::string minute; uint64_t count; };

struct OverviewStats {
    uint64_t total = 0;
    std::vector<PerTypeStat> per_type;
    std::vector<PerMinuteStat> per_minute;
};

struct AppSettings {
    int retain_days = 7;
    int max_events = 200000;
    int batch_interval_ms = 200;
    std::vector<std::string> important_globs;
    bool system_notifications_enabled = true;
};
