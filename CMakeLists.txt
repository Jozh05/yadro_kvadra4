cmake_minimum_required(VERSION 3.16)
project(media_files_monitor VERSION 0.2.0 LANGUAGES CXX)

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

install(TARGETS media_files_monitor RUNTIME DESTINATION bin)
