#pragma once

#include <string>
#include <vector>

namespace media_files_monitor {

struct MediaCatalog {
    std::vector<std::string> audio;
    std::vector<std::string> video;
    std::vector<std::string> images;
};

}  // namespace media_files_monitor
