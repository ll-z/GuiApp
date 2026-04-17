#pragma once
#include <asio.hpp>
#include <string>
#include <functional>

class HttpClient {
public:
    HttpClient(asio::io_context& io);

    void async_get(const std::string& host,
                   const std::string& target,
                   std::function<void(std::string)> callback);

private:
    asio::io_context& io_;
};