#pragma once
#include "../network/HttpClient.h"

class DataService {
public:
    DataService(HttpClient& client) : client_(client) {}

    void fetchRepo(std::function<void(std::string)> cb) {
        client_.async_get("api.github.com", "/repos/slint-ui/slint", cb);
    }

private:
    HttpClient& client_;
};