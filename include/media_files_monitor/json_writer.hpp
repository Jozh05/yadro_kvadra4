#pragma once

#include "media_files_monitor/media_catalog.hpp"

#include <string>

namespace media_files_monitor {

[[nodiscard]] std::string to_json(const MediaCatalog& catalog);

}  // namespace media_files_monitor
