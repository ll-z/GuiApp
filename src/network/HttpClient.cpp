#include "HttpClient.h"
#include <asio/ip/tcp.hpp>
#include <thread>

HttpClient::HttpClient(asio::io_context& io) : io_(io) {}

void HttpClient::async_get(const std::string& host,
                           const std::string& target,
                           std::function<void(std::string)> callback)
{
    std::thread([this, host, target, callback = std::move(callback)]() mutable {
        try {
            asio::ip::tcp::resolver resolver(io_);
            auto endpoints = resolver.resolve(host, "80");

            asio::ip::tcp::socket socket(io_);
            asio::connect(socket, endpoints);

            std::string request =
                "GET " + target + " HTTP/1.1\r\n"
                "Host: " + host + "\r\n"
                "Connection: close\r\n\r\n";

            asio::write(socket, asio::buffer(request));

            std::string response;
            char buf[1024];

            asio::error_code ec;
            while (size_t len = socket.read_some(asio::buffer(buf), ec)) {
                response.append(buf, len);
            }

            callback(std::move(response));
        } catch (...) {
            callback("ERROR");
        }
    }).detach();
}