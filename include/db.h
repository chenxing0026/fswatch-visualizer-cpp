#pragma once
#include "models.h"
#include "sqlite3.h"
#include <string>

class Database {
public:
    Database() = default;
    ~Database();

    bool open(const std::wstring& app_data_dir);
    void close();
    bool init();

    bool upsert_watched_path(const WatchedPath& p);
    std::vector<WatchedPath> list_watched_paths();

    bool upsert_rule(const WatchRule& r);
    std::vector<WatchRule> list_rules();

    bool insert_events(const std::vector<FsEventRecord>& events);
    ListEventsResult list_events(const ListEventsQuery& q);
    FsEventRecord* get_event(const std::string& id);

    OverviewStats get_overview(const std::string& start_time);
    AppSettings get_settings();
    bool set_settings(const AppSettings& s);
    bool cleanup_events(const AppSettings& s, const std::string& cutoff);

private:
    sqlite3* conn_ = nullptr;
    std::string db_path_;
};
