#include "media_files_monitor/app_config.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>

namespace media_files_monitor {
namespace {

std::filesystem::path default_home_directory() {
    if (const char* home = std::getenv("HOME")) {
        if (*home != '\0') {
            return std::filesystem::path(home);
        }
    }

    return std::filesystem::current_path();
}

bool parse_positive_number(std::string_view text, std::int64_t& value) {
    if (text.empty()) {
        return false;
    }

    errno = 0;
    char* end = nullptr;
    const std::string buffer{text};
    const long parsed = std::strtol(buffer.c_str(), &end, 10);

    if (errno != 0 || end == buffer.c_str() || *end != '\0' || parsed <= 0) {
        return false;
    }

    value = parsed;
    return true;
}

}  // namespace

std::string usage_text(const char* executable_name) {
    std::ostringstream out;
    out << "Usage: " << executable_name << " [options]\n\n"
        << "Options:\n"
        << "  --dir <path>         Directory to scan recursively. Default: $HOME\n"
        << "  --interval <seconds> Scan period. Default: 30\n"
        << "  --once               Perform one scan and exit.\n"
        << "  -h, --help           Show this help message\n\n"
        << "Default mode writes JSON to $HOME/.media_files.\n";
    return out.str();
}

ParseResult parse_arguments(int argc, char* argv[]) {
    AppConfig config;
    const auto home = default_home_directory();
    config.scan_root = home;
    config.output_file = home / ".media_files";

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            return ParseResult{std::nullopt, usage_text(argv[0]), true, 0};
        }

        if (arg == "--once") {
            config.run_once = true;
            continue;
        }

        if (arg == "--dir" || arg == "--interval") {
            if (i + 1 >= argc) {
                return ParseResult{
                    std::nullopt,
                    "Missing value for option: " + arg + "\n\n" + usage_text(argv[0]),
                    true,
                    2
                };
            }

            const std::string value = argv[++i];

            if (arg == "--dir") {
                config.scan_root = std::filesystem::path(value);
                continue;
            }

            std::int64_t parsed = 0;
            if (!parse_positive_number(value, parsed)) {
                return ParseResult{
                    std::nullopt,
                    "Expected a positive integer for option: " + arg + "\n\n" + usage_text(argv[0]),
                    true,
                    2
                };
            }

            if (parsed > std::numeric_limits<int>::max()) {
                return ParseResult{std::nullopt, "Interval is too large.\n", true, 2};
            }

            config.interval = std::chrono::seconds(parsed);
            continue;
        }

        return ParseResult{
            std::nullopt,
            "Unknown option: " + arg + "\n\n" + usage_text(argv[0]),
            true,
            2
        };
    }

    std::error_code ec;
    config.scan_root = std::filesystem::weakly_canonical(config.scan_root, ec);
    if (ec) {
        ec.clear();
        config.scan_root = std::filesystem::absolute(config.scan_root, ec);
    }

    ec.clear();
    if (!std::filesystem::exists(config.scan_root, ec) || ec) {
        return ParseResult{
            std::nullopt,
            "Directory does not exist: " + config.scan_root.string() + "\n",
            true,
            2
        };
    }

    ec.clear();
    if (!std::filesystem::is_directory(config.scan_root, ec) || ec) {
        return ParseResult{
            std::nullopt,
            "Path is not a directory: " + config.scan_root.string() + "\n",
            true,
            2
        };
    }

    return ParseResult{config, {}, false, 0};
}

}  // namespace media_files_monitor
