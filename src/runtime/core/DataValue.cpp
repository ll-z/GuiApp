#include "DataValue.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

static std::string trim_copy(std::string s) {
    auto not_space = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

static bool parse_bool_strict(const std::string& t, bool& out) {
    if (t == "true" || t == "1" || t == "True" || t == "TRUE") {
        out = true;
        return true;
    }
    if (t == "false" || t == "0" || t == "False" || t == "FALSE") {
        out = false;
        return true;
    }
    return false;
}

DataValue DataValue::from_wire_string(const std::string& s) {
    DataValue v;
    const std::string t = trim_copy(s);
    if (t.empty()) {
        v.storage = std::monostate{};
        return v;
    }
    bool b{};
    if (parse_bool_strict(t, b)) {
        v.storage = b;
        return v;
    }
    if (t.find('.') != std::string::npos || t.find('e') != std::string::npos || t.find('E') != std::string::npos) {
        char* end = nullptr;
        const double d = std::strtod(t.c_str(), &end);
        if (end == t.c_str() + t.size()) {
            v.storage = d;
            return v;
        }
    } else {
        char* end = nullptr;
        const long long ll = std::strtoll(t.c_str(), &end, 10);
        if (end == t.c_str() + t.size()) {
            v.storage = static_cast<std::int64_t>(ll);
            return v;
        }
    }
    v.storage = t;
    return v;
}

std::string DataValue::to_wire_string() const {
    if (std::holds_alternative<std::monostate>(storage)) {
        return "";
    }
    if (const auto* b = std::get_if<bool>(&storage)) {
        return *b ? "true" : "false";
    }
    if (const auto* i = std::get_if<std::int64_t>(&storage)) {
        return std::to_string(*i);
    }
    if (const auto* d = std::get_if<double>(&storage)) {
        std::ostringstream o;
        o << *d;
        return o.str();
    }
    if (const auto* s = std::get_if<std::string>(&storage)) {
        return *s;
    }
    return "";
}
