#include "media_files_monitor/app_config.hpp"
#include "media_files_monitor/json_writer.hpp"
#include "media_files_monitor/media_scanner.hpp"

#if ENABLE_HTTP
#include "media_files_monitor/http_server.hpp"
#endif

#include <atomic>
#include <chrono>
#include <csignal>
#include <exception>
#include <iostream>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>

namespace {

std::atomic_bool g_stop_requested{false};

extern "C" void handle_signal(int) {
    g_stop_requested.store(true);
}

void install_signal_handlers() {
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);
}

[[nodiscard]] bool stop_was_requested(std::stop_token stop_token = {}) {
    return g_stop_requested.load() || stop_token.stop_requested();
}

[[nodiscard]] bool sleep_until_next_scan(std::chrono::seconds interval,
                                         std::stop_token stop_token = {}) {
    constexpr std::chrono::seconds kSleepSlice{1};
    std::chrono::seconds elapsed{0};

    while (elapsed < interval) {
        if (stop_was_requested(stop_token)) {
            return false;
        }

        const auto remaining = interval - elapsed;
        const auto pause = remaining < kSleepSlice ? remaining : kSleepSlice;
        std::this_thread::sleep_for(pause);
        elapsed += pause;
    }

    return !stop_was_requested(stop_token);
}

std::string scan_to_json(const media_files_monitor::MediaScanner& scanner) {
    const auto catalog = scanner.scan();
    return media_files_monitor::to_json(catalog);
}

int run_file_mode(const media_files_monitor::AppConfig& config) {
    const media_files_monitor::MediaScanner scanner(config.scan_root);

    while (!g_stop_requested.load()) {
        const std::string json = scan_to_json(scanner);
        media_files_monitor::write_text_file_atomically(config.output_file, json);
        std::cerr << "Updated " << config.output_file << " from " << scanner.root() << '\n';

        if (config.run_once) {
            break;
        }

        if (!sleep_until_next_scan(config.interval)) {
            break;
        }
    }

    return 0;
}

#if ENABLE_HTTP
int run_http_mode(const media_files_monitor::AppConfig& config) {
    const media_files_monitor::MediaScanner scanner(config.scan_root);
    std::mutex latest_json_mutex;
    std::string latest_json = scan_to_json(scanner);

    std::jthread scan_thread([&](std::stop_token stop_token) {
        while (!stop_was_requested(stop_token)) {
            if (!sleep_until_next_scan(config.interval, stop_token)) {
                break;
            }

            std::string refreshed_json = scan_to_json(scanner);
            {
                std::scoped_lock lock(latest_json_mutex);
                latest_json = std::move(refreshed_json);
            }

            std::cerr << "Refreshed in-memory media index from " << scanner.root() << '\n';
        }
    });

    try {
        media_files_monitor::HttpServer server(config.http_port, [&]() {
            std::scoped_lock lock(latest_json_mutex);
            return latest_json;
        });
        server.run(g_stop_requested);
    } catch (...) {
        scan_thread.request_stop();
        throw;
    }

    scan_thread.request_stop();
    return 0;
}
#endif

}  // namespace

int main(int argc, char* argv[]) {
    install_signal_handlers();

    const auto parse_result = media_files_monitor::parse_arguments(argc, argv);
    if (parse_result.should_exit) {
        std::cerr << parse_result.message;
        return parse_result.exit_code;
    }

    try {
        const auto& config = *parse_result.config;

#if ENABLE_HTTP
        if (config.http_mode) {
            return run_http_mode(config);
        }
#endif

        return run_file_mode(config);
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
}
