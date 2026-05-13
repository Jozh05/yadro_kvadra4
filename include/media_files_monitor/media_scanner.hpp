#pragma once

#include "media_files_monitor/media_catalog.hpp"

#include <filesystem>

namespace media_files_monitor {

class MediaScanner {
public:
    explicit MediaScanner(std::filesystem::path root);

    const std::filesystem::path& root() const noexcept;
    [[nodiscard]] MediaCatalog scan() const;

private:
    std::filesystem::path root_;
};

}  // namespace media_files_monitor
