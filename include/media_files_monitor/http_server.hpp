#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>

namespace media_files_monitor {

class HttpServer {
public:
    using ContentProvider = std::function<std::string()>;

    HttpServer(std::uint16_t port, ContentProvider content_provider);
    void run(const std::atomic_bool& stop_requested) const;

private:
    std::uint16_t port_;
    ContentProvider content_provider_;
};

}  // namespace media_files_monitor
