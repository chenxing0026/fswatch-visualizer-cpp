#include "utils.h"
#include "cJSON.h"
#include <windows.h>
#include <shlwapi.h>
#include <bcrypt.h>
#include <cstdio>
#include <cstring>
#include <vector>

#pragma comment(lib, "bcrypt.lib")

std::string uuid_gen() {
    unsigned char bytes[16];
    BCryptGenRandom(nullptr, bytes, 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    bytes[6] = (bytes[6] & 0x0F) | 0x40;
    bytes[8] = (bytes[8] & 0x3F) | 0x80;
    char buf[37];
    sprintf_s(buf, "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
        bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6], bytes[7],
        bytes[8], bytes[9], bytes[10], bytes[11], bytes[12], bytes[13], bytes[14], bytes[15]);
    return buf;
}

std::string time_now_iso() {
    SYSTEMTIME st;
    GetSystemTime(&st);
    char buf[32];
    sprintf_s(buf, "%04d-%02d-%02dT%02d:%02d:%02dZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

std::string time_subtract_minutes(const std::string& iso, int minutes) {
    SYSTEMTIME st = {};
    int y, m, d, h, mi, s;
    if (sscanf_s(iso.c_str(), "%d-%d-%dT%d:%d:%d", &y, &m, &d, &h, &mi, &s) == 6) {
        st.wYear = (WORD)y; st.wMonth = (WORD)m; st.wDay = (WORD)d;
        st.wHour = (WORD)h; st.wMinute = (WORD)mi; st.wSecond = (WORD)s;
    }
    FILETIME ft;
    SystemTimeToFileTime(&st, &ft);
    ULARGE_INTEGER uli;
    uli.LowPart = ft.dwLowDateTime;
    uli.HighPart = ft.dwHighDateTime;
    uli.QuadPart -= static_cast<ULONGLONG>(minutes) * 60 * 10000000ULL;
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;
    FileTimeToSystemTime(&ft, &st);
    char buf[32];
    sprintf_s(buf, "%04d-%02d-%02dT%02d:%02d:%02dZ", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    return buf;
}

std::wstring format_bytes(int64_t bytes) {
    if (bytes < 0) return L"-";
    wchar_t buf[32];
    if (bytes < 1024) { _snwprintf_s(buf, 32, _TRUNCATE, L"%lld B", bytes); return buf; }
    const wchar_t* units[] = { L"KB", L"MB", L"GB", L"TB" };
    double v = (double)bytes / 1024.0;
    int idx = 0;
    while (v >= 1024.0 && idx < 3) { v /= 1024.0; idx++; }
    if (v >= 10.0) _snwprintf_s(buf, 32, _TRUNCATE, L"%.0f %s", v, units[idx]);
    else _snwprintf_s(buf, 32, _TRUNCATE, L"%.1f %s", v, units[idx]);
    return buf;
}

std::wstring format_short_path(const std::wstring& path) {
    std::vector<const wchar_t*> parts;
    const wchar_t* p = path.c_str();
    while (*p) {
        while (*p == L'\\' || *p == L'/') p++;
        if (!*p) break;
        parts.push_back(p);
        while (*p && *p != L'\\' && *p != L'/') p++;
    }
    if (parts.size() <= 3) return path;
    std::wstring first(path.c_str(), parts[1] - path.c_str() - 1);
    return first + L"\\...\\" + parts[parts.size() - 2];
}

int64_t derive_delta(const FsEventRecord& e) {
    if (e.size_before < 0 || e.size_after < 0) return 0;
    return e.size_after - e.size_before;
}

std::string json_serialize_settings(const AppSettings& s) {
    cJSON* root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "retainDays", s.retain_days);
    cJSON_AddNumberToObject(root, "maxEvents", s.max_events);
    cJSON_AddNumberToObject(root, "batchIntervalMs", s.batch_interval_ms);
    cJSON_AddBoolToObject(root, "systemNotificationsEnabled", s.system_notifications_enabled);
    cJSON* globs = cJSON_AddArrayToObject(root, "importantGlobs");
    for (auto& g : s.important_globs) cJSON_AddItemToArray(globs, cJSON_CreateString(g.c_str()));
    char* str = cJSON_PrintUnformatted(root);
    std::string result(str);
    cJSON_free(str);
    cJSON_Delete(root);
    return result;
}

AppSettings json_deserialize_settings(const std::string& json) {
    AppSettings s;
    cJSON* root = cJSON_Parse(json.c_str());
    if (!root) return s;
    cJSON* v;
    v = cJSON_GetObjectItem(root, "retainDays"); if (v) s.retain_days = v->valueint;
    v = cJSON_GetObjectItem(root, "maxEvents"); if (v) s.max_events = v->valueint;
    v = cJSON_GetObjectItem(root, "batchIntervalMs"); if (v) s.batch_interval_ms = v->valueint;
    v = cJSON_GetObjectItem(root, "systemNotificationsEnabled"); if (v) s.system_notifications_enabled = cJSON_IsTrue(v);
    cJSON* globs = cJSON_GetObjectItem(root, "importantGlobs");
    if (globs) {
        int n = cJSON_GetArraySize(globs);
        for (int i = 0; i < n; i++) {
            cJSON* item = cJSON_GetArrayItem(globs, i);
            s.important_globs.push_back(item->valuestring);
        }
    }
    cJSON_Delete(root);
    return s;
}

std::string json_serialize_strings(const std::vector<std::string>& v) {
    cJSON* arr = cJSON_CreateArray();
    for (auto& s : v) cJSON_AddItemToArray(arr, cJSON_CreateString(s.c_str()));
    char* str = cJSON_PrintUnformatted(arr);
    std::string result(str);
    cJSON_free(str);
    cJSON_Delete(arr);
    return result;
}

std::vector<std::string> json_deserialize_strings(const std::string& json) {
    std::vector<std::string> result;
    cJSON* arr = cJSON_Parse(json.c_str());
    if (!arr || !cJSON_IsArray(arr)) { cJSON_Delete(arr); return result; }
    int n = cJSON_GetArraySize(arr);
    for (int i = 0; i < n; i++) result.push_back(cJSON_GetArrayItem(arr, i)->valuestring);
    cJSON_Delete(arr);
    return result;
}

std::string json_serialize_event_types(const std::vector<EventType>& v) {
    cJSON* arr = cJSON_CreateArray();
    for (auto t : v) cJSON_AddItemToArray(arr, cJSON_CreateString(event_type_str(t)));
    char* str = cJSON_PrintUnformatted(arr);
    std::string result(str);
    cJSON_free(str);
    cJSON_Delete(arr);
    return result;
}

std::vector<EventType> json_deserialize_event_types(const std::string& json) {
    std::vector<EventType> result;
    cJSON* arr = cJSON_Parse(json.c_str());
    if (!arr || !cJSON_IsArray(arr)) { cJSON_Delete(arr); return result; }
    int n = cJSON_GetArraySize(arr);
    for (int i = 0; i < n; i++) result.push_back(str_event_type(cJSON_GetArrayItem(arr, i)->valuestring));
    cJSON_Delete(arr);
    return result;
}

int glob_match(const std::wstring& pattern, const std::wstring& path) {
    return PathMatchSpecW(path.c_str(), pattern.c_str()) ? 1 : 0;
}
