#pragma once

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>

namespace media_files_monitor {

struct AppConfig {
    std::filesystem::path scan_root;
    std::filesystem::path output_file;
    std::chrono::seconds interval{30};
    bool run_once{false};
};

struct ParseResult {
    std::optional<AppConfig> config;
    std::string message;
    bool should_exit{false};
    int exit_code{0};
};

ParseResult parse_arguments(int argc, char* argv[]);
std::string usage_text(const char* executable_name);

}  // namespace media_files_monitor
