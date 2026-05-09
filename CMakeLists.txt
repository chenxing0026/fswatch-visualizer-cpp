cmake_minimum_required(VERSION 3.20)
project(fswatch_visualizer LANGUAGES C CXX RC)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} /I${CMAKE_CURRENT_SOURCE_DIR}/resources")

add_executable(fswatch_visualizer WIN32
    src/main.cpp
    src/models.cpp
    src/db.cpp
    src/watcher.cpp
    src/utils.cpp
    src/ui_main.cpp
    src/ui_tabs.cpp
    src/ui_dashboard.cpp
    src/ui_events.cpp
    src/ui_watchconfig.cpp
    src/ui_settings.cpp
    src/ui_charts.cpp
    src/ui_controls.cpp
    lib/sqlite3.c
    lib/cJSON.c
    resources/app.rc
)

set_target_properties(fswatch_visualizer PROPERTIES
    VS_DPI_AWARE "PerMonitor"
)

target_include_directories(fswatch_visualizer PRIVATE include lib)
target_link_libraries(fswatch_visualizer PRIVATE
    comctl32 gdi32 shell32 uuid ole32 dwmapi shlwapi advapi32 bcrypt msimg32
)
target_compile_definitions(fswatch_visualizer PRIVATE
    UNICODE _UNICODE
    WINVER=0x0A00 _WIN32_WINNT=0x0A00
    NOMINMAX
)
