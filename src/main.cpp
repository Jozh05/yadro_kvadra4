#include "media_files_monitor/json_writer.hpp"
#include "media_files_monitor/media_scanner.hpp"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>

namespace {

std::filesystem::path default_home_directory() {
    if (const char* home = std::getenv("HOME")) {
        if (*home != '\0') {
            return std::filesystem::path(home);
        }
    }

    return std::filesystem::current_path();
}

}  // namespace

int main() {
    try {
        const media_files_monitor::MediaScanner scanner(default_home_directory());
        std::cout << media_files_monitor::to_json(scanner.scan());
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
}
