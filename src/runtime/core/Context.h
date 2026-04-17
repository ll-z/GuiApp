#pragma once
#include <unordered_map>
#include <string>
#include <any>

class Context {
public:
    template<typename T>
    void set(const std::string& key, T value) {
        data_[key] = value;
    }

    template<typename T>
    T get(const std::string& key) {
        return std::any_cast<T>(data_[key]);
    }

private:
    std::unordered_map<std::string, std::any> data_;
};