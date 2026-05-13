#include "media_files_monitor/http_server.hpp"

#include <httplib.h>

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>

namespace media_files_monitor {

HttpServer::HttpServer(std::uint16_t port, ContentProvider content_provider)
    : port_(port), content_provider_(std::move(content_provider)) {}

void HttpServer::run(const std::atomic_bool& stop_requested) const {
    httplib::Server server;

    server.set_read_timeout(std::chrono::seconds(5));
    server.set_write_timeout(std::chrono::seconds(5));
    server.set_keep_alive_timeout(2);
    server.set_keep_alive_max_count(1);

    server.Get("/media_files", [&](const httplib::Request&, httplib::Response& response) {
        response.status = 200;
        response.set_content(
            content_provider_(),
            "application/json; charset=utf-8"
        );
    });

    std::jthread stop_thread([&](std::stop_token stop_token) {
        while (!stop_token.stop_requested() && !stop_requested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        server.stop();
    });

    std::cerr
        << "HTTP endpoint is available at http://localhost:"
        << port_
        << "/media_files\n";

    const bool listen_started = server.listen("127.0.0.1", port_);

    stop_thread.request_stop();

    if (!listen_started && !stop_requested.load()) {
        throw std::runtime_error(
            "Cannot start HTTP server on 127.0.0.1:" + std::to_string(port_)
        );
    }
}

}  // namespace media_files_monitor
