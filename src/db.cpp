#include "db.h"
#include "utils.h"
#include <cstdio>
#include <cstring>

Database::~Database() { close(); }

bool Database::open(const std::wstring& app_data_dir) {
    char path[MAX_PATH];
    WideCharToMultiByte(CP_UTF8, 0, app_data_dir.c_str(), -1, path, MAX_PATH, nullptr, nullptr);
    strcat_s(path, "\\fswatch.db");
    db_path_ = path;

    if (sqlite3_open(path, &conn_) != SQLITE_OK) return false;
    sqlite3_exec(conn_, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);
    sqlite3_exec(conn_, "PRAGMA synchronous=NORMAL;", nullptr, nullptr, nullptr);
    return true;
}

void Database::close() {
    if (conn_) { sqlite3_close(conn_); conn_ = nullptr; }
}

bool Database::init() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS watched_paths (id TEXT PRIMARY KEY, path TEXT NOT NULL, recursive INTEGER NOT NULL DEFAULT 1, enabled INTEGER NOT NULL DEFAULT 1, created_at TEXT NOT NULL);"
        "CREATE TABLE IF NOT EXISTS watch_rules (id TEXT PRIMARY KEY, include_globs TEXT NOT NULL, exclude_globs TEXT NOT NULL, event_types TEXT NOT NULL, enabled INTEGER NOT NULL DEFAULT 1, created_at TEXT NOT NULL);"
        "CREATE TABLE IF NOT EXISTS fs_event_records (id TEXT PRIMARY KEY, occurred_at TEXT NOT NULL, event_type TEXT NOT NULL, full_path TEXT NOT NULL, base_path_id TEXT NOT NULL, rule_id TEXT, size_before INTEGER, size_after INTEGER, process_name TEXT, username TEXT, important INTEGER NOT NULL DEFAULT 0);"
        "CREATE INDEX IF NOT EXISTS idx_events_time ON fs_event_records(occurred_at);"
        "CREATE INDEX IF NOT EXISTS idx_events_path ON fs_event_records(full_path);"
        "CREATE INDEX IF NOT EXISTS idx_events_base_path ON fs_event_records(base_path_id);"
        "CREATE TABLE IF NOT EXISTS app_settings (key TEXT PRIMARY KEY, value TEXT NOT NULL);";
    return sqlite3_exec(conn_, sql, nullptr, nullptr, nullptr) == SQLITE_OK;
}

static std::wstring utf8_to_wide(const char* s) {
    if (!s) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring result(len - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s, -1, &result[0], len);
    return result;
}

static std::string wide_to_utf8(const std::wstring& s) {
    int len = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(len - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, &result[0], len, nullptr, nullptr);
    return result;
}

bool Database::upsert_watched_path(const WatchedPath& p) {
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "INSERT INTO watched_paths (id, path, recursive, enabled, created_at) VALUES (?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET path=excluded.path, recursive=excluded.recursive, enabled=excluded.enabled", -1, &stmt, nullptr);
    auto path_utf8 = wide_to_utf8(p.path);
    sqlite3_bind_text(stmt, 1, p.id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, path_utf8.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 3, p.recursive ? 1 : 0);
    sqlite3_bind_int(stmt, 4, p.enabled ? 1 : 0);
    sqlite3_bind_text(stmt, 5, p.created_at.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<WatchedPath> Database::list_watched_paths() {
    std::vector<WatchedPath> result;
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "SELECT id, path, recursive, enabled, created_at FROM watched_paths ORDER BY created_at DESC", -1, &stmt, nullptr);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        WatchedPath p;
        p.id = (const char*)sqlite3_column_text(stmt, 0);
        p.path = utf8_to_wide((const char*)sqlite3_column_text(stmt, 1));
        p.recursive = sqlite3_column_int(stmt, 2) != 0;
        p.enabled = sqlite3_column_int(stmt, 3) != 0;
        p.created_at = (const char*)sqlite3_column_text(stmt, 4);
        result.push_back(std::move(p));
    }
    sqlite3_finalize(stmt);
    return result;
}

bool Database::upsert_rule(const WatchRule& r) {
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "INSERT INTO watch_rules (id, include_globs, exclude_globs, event_types, enabled, created_at) VALUES (?,?,?,?,?,?) ON CONFLICT(id) DO UPDATE SET include_globs=excluded.include_globs, exclude_globs=excluded.exclude_globs, event_types=excluded.event_types, enabled=excluded.enabled", -1, &stmt, nullptr);
    auto inc = json_serialize_strings(r.include_globs);
    auto exc = json_serialize_strings(r.exclude_globs);
    auto evt = json_serialize_event_types(r.event_types);
    sqlite3_bind_text(stmt, 1, r.id.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, inc.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, exc.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, evt.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 5, r.enabled ? 1 : 0);
    sqlite3_bind_text(stmt, 6, r.created_at.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

std::vector<WatchRule> Database::list_rules() {
    std::vector<WatchRule> result;
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "SELECT id, include_globs, exclude_globs, event_types, enabled, created_at FROM watch_rules ORDER BY created_at DESC", -1, &stmt, nullptr);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        WatchRule r;
        r.id = (const char*)sqlite3_column_text(stmt, 0);
        r.include_globs = json_deserialize_strings((const char*)sqlite3_column_text(stmt, 1));
        r.exclude_globs = json_deserialize_strings((const char*)sqlite3_column_text(stmt, 2));
        r.event_types = json_deserialize_event_types((const char*)sqlite3_column_text(stmt, 3));
        r.enabled = sqlite3_column_int(stmt, 4) != 0;
        r.created_at = (const char*)sqlite3_column_text(stmt, 5);
        result.push_back(std::move(r));
    }
    sqlite3_finalize(stmt);
    return result;
}

bool Database::insert_events(const std::vector<FsEventRecord>& events) {
    if (events.empty()) return true;
    sqlite3_exec(conn_, "BEGIN TRANSACTION", nullptr, nullptr, nullptr);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "INSERT INTO fs_event_records (id, occurred_at, event_type, full_path, base_path_id, rule_id, size_before, size_after, important) VALUES (?,?,?,?,?,?,?,?,?)", -1, &stmt, nullptr);
    for (auto& e : events) {
        auto fp = wide_to_utf8(e.full_path);
        sqlite3_bind_text(stmt, 1, e.id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, e.occurred_at.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, event_type_str(e.event_type), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 4, fp.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 5, e.base_path_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 6, e.rule_id.empty() ? nullptr : e.rule_id.c_str(), -1, SQLITE_TRANSIENT);
        if (e.size_before >= 0) sqlite3_bind_int64(stmt, 7, e.size_before); else sqlite3_bind_null(stmt, 7);
        if (e.size_after >= 0) sqlite3_bind_int64(stmt, 8, e.size_after); else sqlite3_bind_null(stmt, 8);
        sqlite3_bind_int(stmt, 9, e.important ? 1 : 0);
        sqlite3_step(stmt);
        sqlite3_reset(stmt);
    }
    sqlite3_finalize(stmt);
    sqlite3_exec(conn_, "COMMIT", nullptr, nullptr, nullptr);
    return true;
}

ListEventsResult Database::list_events(const ListEventsQuery& q) {
    ListEventsResult result;
    std::string sql = "SELECT id, occurred_at, event_type, full_path, base_path_id, rule_id, size_before, size_after, important FROM fs_event_records";
    std::string where;

    if (!q.event_types.empty()) {
        where += "event_type IN (";
        for (size_t i = 0; i < q.event_types.size(); i++) {
            if (i > 0) where += ",";
            where += std::string("'") + event_type_str(q.event_types[i]) + "'";
        }
        where += ")";
    }
    if (!q.start_time.empty()) {
        if (!where.empty()) where += " AND ";
        where += "occurred_at >= '" + q.start_time + "'";
    }
    if (!q.end_time.empty()) {
        if (!where.empty()) where += " AND ";
        where += "occurred_at <= '" + q.end_time + "'";
    }
    if (!where.empty()) sql += " WHERE " + where;
    sql += q.sort_desc ? " ORDER BY occurred_at DESC, id DESC" : " ORDER BY occurred_at ASC, id ASC";

    int limit = q.limit > 0 ? (q.limit < 500 ? q.limit : 500) : 200;
    sql += " LIMIT " + std::to_string(limit + 1);

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(conn_, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return result;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        FsEventRecord e;
        e.id = (const char*)sqlite3_column_text(stmt, 0);
        e.occurred_at = (const char*)sqlite3_column_text(stmt, 1);
        e.event_type = str_event_type((const char*)sqlite3_column_text(stmt, 2));
        e.full_path = utf8_to_wide((const char*)sqlite3_column_text(stmt, 3));
        e.base_path_id = (const char*)sqlite3_column_text(stmt, 4);
        auto ri = (const char*)sqlite3_column_text(stmt, 5);
        if (ri) e.rule_id = ri;
        if (sqlite3_column_type(stmt, 6) != SQLITE_NULL) e.size_before = sqlite3_column_int64(stmt, 6);
        if (sqlite3_column_type(stmt, 7) != SQLITE_NULL) e.size_after = sqlite3_column_int64(stmt, 7);
        e.important = sqlite3_column_int(stmt, 8) != 0;
        result.items.push_back(std::move(e));
    }
    sqlite3_finalize(stmt);

    if ((int)result.items.size() > limit) {
        auto& last = result.items[limit - 1];
        result.next_cursor = last.occurred_at + "|" + last.id;
        result.items.resize(limit);
    }
    return result;
}

FsEventRecord* Database::get_event(const std::string& id) {
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "SELECT id, occurred_at, event_type, full_path, base_path_id, rule_id, size_before, size_after, important FROM fs_event_records WHERE id=?1", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, id.c_str(), -1, SQLITE_TRANSIENT);
    FsEventRecord* e = nullptr;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        e = new FsEventRecord();
        e->id = (const char*)sqlite3_column_text(stmt, 0);
        e->occurred_at = (const char*)sqlite3_column_text(stmt, 1);
        e->event_type = str_event_type((const char*)sqlite3_column_text(stmt, 2));
        e->full_path = utf8_to_wide((const char*)sqlite3_column_text(stmt, 3));
        e->base_path_id = (const char*)sqlite3_column_text(stmt, 4);
        auto ri = (const char*)sqlite3_column_text(stmt, 5);
        if (ri) e->rule_id = ri;
        if (sqlite3_column_type(stmt, 6) != SQLITE_NULL) e->size_before = sqlite3_column_int64(stmt, 6);
        if (sqlite3_column_type(stmt, 7) != SQLITE_NULL) e->size_after = sqlite3_column_int64(stmt, 7);
        e->important = sqlite3_column_int(stmt, 8) != 0;
    }
    sqlite3_finalize(stmt);
    return e;
}

OverviewStats Database::get_overview(const std::string& start_time) {
    OverviewStats stats;
    sqlite3_stmt* stmt;

    sqlite3_prepare_v2(conn_, "SELECT COUNT(*) FROM fs_event_records WHERE occurred_at >= ?1", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, start_time.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(stmt) == SQLITE_ROW) stats.total = sqlite3_column_int64(stmt, 0);
    sqlite3_finalize(stmt);

    sqlite3_prepare_v2(conn_, "SELECT event_type, COUNT(*) FROM fs_event_records WHERE occurred_at >= ?1 GROUP BY event_type", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, start_time.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        stats.per_type.push_back({ str_event_type((const char*)sqlite3_column_text(stmt, 0)), (uint64_t)sqlite3_column_int64(stmt, 1) });
    }
    sqlite3_finalize(stmt);

    sqlite3_prepare_v2(conn_, "SELECT substr(occurred_at, 1, 16), COUNT(*) FROM fs_event_records WHERE occurred_at >= ?1 GROUP BY 1 ORDER BY 1", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, start_time.c_str(), -1, SQLITE_TRANSIENT);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        stats.per_minute.push_back({ (const char*)sqlite3_column_text(stmt, 0), (uint64_t)sqlite3_column_int64(stmt, 1) });
    }
    sqlite3_finalize(stmt);
    return stats;
}

AppSettings Database::get_settings() {
    AppSettings s;
    s.important_globs = { "**/.env", "**/*.pem", "**/*.key", "**/.ssh/**" };

    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "SELECT value FROM app_settings WHERE key='settings'", -1, &stmt, nullptr);
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        s = json_deserialize_settings((const char*)sqlite3_column_text(stmt, 0));
    }
    sqlite3_finalize(stmt);
    return s;
}

bool Database::set_settings(const AppSettings& s) {
    auto json = json_serialize_settings(s);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(conn_, "INSERT INTO app_settings (key, value) VALUES ('settings', ?1) ON CONFLICT(key) DO UPDATE SET value=excluded.value", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, json.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

bool Database::cleanup_events(const AppSettings& s, const std::string& cutoff) {
    if (s.retain_days > 0) {
        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(conn_, "DELETE FROM fs_event_records WHERE occurred_at < ?1", -1, &stmt, nullptr);
        sqlite3_bind_text(stmt, 1, cutoff.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
    if (s.max_events > 0) {
        char sql[256];
        sprintf_s(sql, "DELETE FROM fs_event_records WHERE id IN (SELECT id FROM fs_event_records ORDER BY occurred_at DESC, id DESC LIMIT -1 OFFSET %d)", s.max_events);
        sqlite3_exec(conn_, sql, nullptr, nullptr, nullptr);
    }
    return true;
}
