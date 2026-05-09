#pragma once
#include "models.h"
#include <string>
#include <cstdint>

std::wstring format_bytes(int64_t bytes);
std::wstring format_short_path(const std::wstring& path);
int64_t derive_delta(const FsEventRecord& e);

std::string uuid_gen();
std::string time_now_iso();
std::string time_subtract_minutes(const std::string& iso, int minutes);

std::string json_serialize_settings(const AppSettings& s);
AppSettings json_deserialize_settings(const std::string& json);
std::string json_serialize_strings(const std::vector<std::string>& v);
std::vector<std::string> json_deserialize_strings(const std::string& json);
std::string json_serialize_event_types(const std::vector<EventType>& v);
std::vector<EventType> json_deserialize_event_types(const std::string& json);

#include <shlwapi.h>
int glob_match(const std::wstring& pattern, const std::wstring& path);
