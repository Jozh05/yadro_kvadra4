#include "media_files_monitor/app_config.hpp"
#include "media_files_monitor/json_writer.hpp"
#include "media_files_monitor/media_scanner.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <exception>
#include <iostream>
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

[[nodiscard]] bool sleep_until_next_scan(std::chrono::seconds interval) {
    constexpr std::chrono::seconds kSleepSlice{1};
    std::chrono::seconds elapsed{0};

    while (elapsed < interval) {
        if (g_stop_requested.load()) {
            return false;
        }

        const auto remaining = interval - elapsed;
        const auto pause = remaining < kSleepSlice ? remaining : kSleepSlice;
        std::this_thread::sleep_for(pause);
        elapsed += pause;
    }

    return !g_stop_requested.load();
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

}  // namespace

int main(int argc, char* argv[]) {
    install_signal_handlers();

    const auto parse_result = media_files_monitor::parse_arguments(argc, argv);
    if (parse_result.should_exit) {
        std::cerr << parse_result.message;
        return parse_result.exit_code;
    }

    try {
        return run_file_mode(*parse_result.config);
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
}
