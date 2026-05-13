#include "media_files_monitor/media_scanner.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>
#include <ranges>
#include <string>
#include <unordered_set>

namespace media_files_monitor {
namespace {

using ExtensionSet = std::unordered_set<std::string>;

const ExtensionSet kAudioExtensions{
    ".mp3", ".wav", ".flac", ".ogg", ".aac", ".m4a"
};

const ExtensionSet kVideoExtensions{
    ".mp4", ".mkv", ".avi", ".mov", ".mpg", ".mpeg", ".webm"
};

const ExtensionSet kImageExtensions{
    ".jpg", ".jpeg", ".png", ".gif", ".bmp", ".webp", ".tif", ".tiff"
};

std::string lower_copy(std::string value) {
    std::ranges::transform(value, value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

std::string relative_display_path(const std::filesystem::path& file,
                                  const std::filesystem::path& root) {
    std::error_code ec;
    const auto relative = std::filesystem::relative(file, root, ec);
    if (!ec && !relative.empty()) {
        return relative.generic_string();
    }
    return file.filename().generic_string();
}

void sort_catalog(MediaCatalog& catalog) {
    std::ranges::sort(catalog.audio);
    std::ranges::sort(catalog.video);
    std::ranges::sort(catalog.images);
}

}  // namespace

MediaScanner::MediaScanner(std::filesystem::path root)
    : root_(std::move(root)) {}

const std::filesystem::path& MediaScanner::root() const noexcept {
    return root_;
}

MediaCatalog MediaScanner::scan() const {
    MediaCatalog catalog;
    std::error_code ec;

    const auto options = std::filesystem::directory_options::skip_permission_denied;
    auto iterator = std::filesystem::recursive_directory_iterator(root_, options, ec);
    const auto end = std::filesystem::recursive_directory_iterator();

    if (ec) {
        std::cerr << "Failed to start directory scan for " << root_ << ": " << ec.message() << '\n';
        return catalog;
    }

    while (iterator != end) {
        const auto entry = *iterator;
        ec.clear();

        if (entry.is_regular_file(ec) && !ec) {
            const std::string extension = lower_copy(entry.path().extension().string());
            const std::string display_path = relative_display_path(entry.path(), root_);

            if (kAudioExtensions.contains(extension)) {
                catalog.audio.push_back(display_path);
            } else if (kVideoExtensions.contains(extension)) {
                catalog.video.push_back(display_path);
            } else if (kImageExtensions.contains(extension)) {
                catalog.images.push_back(display_path);
            }
        }

        ec.clear();
        iterator.increment(ec);
        if (ec) {
            std::cerr << "Skipping directory entry during scan: " << ec.message() << '\n';
            ec.clear();
        }
    }

    sort_catalog(catalog);
    return catalog;
}

}  // namespace media_files_monitor
