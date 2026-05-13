cmake_minimum_required(VERSION 3.16)
project(media_files_monitor VERSION 1.2.0 LANGUAGES CXX)

option(
    ENABLE_HTTP
    "Enable HTTP mode via cpp-httplib"
    OFF
)

add_executable(media_files_monitor
    src/main.cpp
    src/app_config.cpp
    src/media_scanner.cpp
    src/json_writer.cpp
)

target_include_directories(media_files_monitor PRIVATE include)
target_compile_features(media_files_monitor PRIVATE cxx_std_20)
set_target_properties(media_files_monitor PROPERTIES
    CXX_EXTENSIONS OFF
)

target_compile_options(media_files_monitor PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_definitions(media_files_monitor PRIVATE
    ENABLE_HTTP=$<BOOL:${ENABLE_HTTP}>
)

find_package(Threads REQUIRED)
target_link_libraries(media_files_monitor PRIVATE Threads::Threads)

if(ENABLE_HTTP)
    include(FetchContent)

    FetchContent_Declare(
        cpp_httplib
        GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
        GIT_TAG        v0.28.0
        GIT_SHALLOW    TRUE
    )

    FetchContent_MakeAvailable(cpp_httplib)

    target_sources(media_files_monitor PRIVATE
        src/http_server.cpp
    )

    target_include_directories(media_files_monitor PRIVATE
        ${cpp_httplib_SOURCE_DIR}
    )
endif()

install(TARGETS media_files_monitor RUNTIME DESTINATION bin)
