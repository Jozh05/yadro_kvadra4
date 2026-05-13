#pragma once

#include "media_files_monitor/media_catalog.hpp"

#include <filesystem>
#include <string>

namespace media_files_monitor {

[[nodiscard]] std::string to_json(const MediaCatalog& catalog);
void write_text_file_atomically(const std::filesystem::path& path, const std::string& content);

}  // namespace media_files_monitor
