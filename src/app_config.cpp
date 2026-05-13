#include "media_files_monitor/app_config.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>

#ifndef ENABLE_HTTP
#define ENABLE_HTTP 0
#endif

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

#if !ENABLE_HTTP
ParseResult http_support_disabled_result() {
    return ParseResult{
        std::nullopt,
        "HTTP support is disabled in this build.\n"
        "Reconfigure with -DENABLE_HTTP=ON to enable it.\n",
        true,
        2
    };
}
#endif

}  // namespace

std::string usage_text(const char* executable_name) {
    std::ostringstream out;
    out << "Usage: " << executable_name << " [options]\n\n"
        << "Options:\n"
        << "  --dir <path>         Directory to scan recursively. Default: $HOME\n"
        << "  --interval <seconds> Scan period. Default: 30\n";

#if ENABLE_HTTP
    out << "  --http               Serve JSON at http://localhost:1234/media_files\n"
        << "  --port <port>        HTTP port, valid only together with --http. Default: 1234\n";
#endif

    out << "  --once               Perform one scan and exit.\n"
        << "  -h, --help           Show this help message\n\n"
        << "Default mode writes JSON to $HOME/.media_files.\n";

#if !ENABLE_HTTP
    out << "\n"
        << "HTTP mode is not included in this build.\n"
        << "Configure with -DENABLE_HTTP=ON to enable it.\n";
#endif

    return out.str();
}

ParseResult parse_arguments(int argc, char* argv[]) {
    AppConfig config;
    const auto home = default_home_directory();
    config.scan_root = home;
    config.output_file = home / ".media_files";

#if ENABLE_HTTP
    bool custom_port = false;
#endif

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            return ParseResult{std::nullopt, usage_text(argv[0]), true, 0};
        }

        if (arg == "--http") {
#if ENABLE_HTTP
            config.http_mode = true;
            continue;
#else
            return http_support_disabled_result();
#endif
        }

        if (arg == "--port") {
#if ENABLE_HTTP
            if (i + 1 >= argc) {
                return ParseResult{
                    std::nullopt,
                    "Missing value for option: " + arg + "\n\n" + usage_text(argv[0]),
                    true,
                    2
                };
            }

            const std::string value = argv[++i];
            std::int64_t parsed = 0;
            if (!parse_positive_number(value, parsed)) {
                return ParseResult{
                    std::nullopt,
                    "Expected a positive integer for option: " + arg + "\n\n" + usage_text(argv[0]),
                    true,
                    2
                };
            }

            if (parsed > std::numeric_limits<std::uint16_t>::max()) {
                return ParseResult{std::nullopt, "Port must fit into uint16_t.\n", true, 2};
            }

            config.http_port = static_cast<std::uint16_t>(parsed);
            custom_port = true;
            continue;
#else
            return http_support_disabled_result();
#endif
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

#if ENABLE_HTTP
    if (custom_port && !config.http_mode) {
        return ParseResult{std::nullopt, "--port is valid only together with --http.\n", true, 2};
    }

    if (config.http_mode && config.run_once) {
        return ParseResult{std::nullopt, "--once cannot be used together with --http.\n", true, 2};
    }
#endif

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
