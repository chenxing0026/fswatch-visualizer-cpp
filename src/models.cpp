#include "models.h"
#include <cstring>

const char* event_type_str(EventType t) {
    switch (t) {
        case EventType::Create: return "create";
        case EventType::Modify: return "modify";
        case EventType::Delete: return "delete";
        case EventType::Rename: return "rename";
    }
    return "modify";
}

EventType str_event_type(const char* s) {
    if (strcmp(s, "create") == 0) return EventType::Create;
    if (strcmp(s, "delete") == 0) return EventType::Delete;
    if (strcmp(s, "rename") == 0) return EventType::Rename;
    return EventType::Modify;
}

void event_type_label(EventType t, wchar_t* out, int len) {
    switch (t) {
        case EventType::Create: wcsncpy_s(out, len, L"\x521B\x5EFA", _TRUNCATE); break;
        case EventType::Modify: wcsncpy_s(out, len, L"\x4FEE\x6539", _TRUNCATE); break;
        case EventType::Delete: wcsncpy_s(out, len, L"\x5220\x9664", _TRUNCATE); break;
        case EventType::Rename: wcsncpy_s(out, len, L"\x91CD\x547D\x540D", _TRUNCATE); break;
        default: wcsncpy_s(out, len, L"?", _TRUNCATE); break;
    }
}
