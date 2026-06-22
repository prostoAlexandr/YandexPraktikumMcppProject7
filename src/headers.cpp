#include "headers.h"

#include <cstddef>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_set>

using namespace std::string_view_literals;

using Callback = std::function<void(std::string_view, std::string_view)>;

void iterHeaders(std::string_view req, Callback &&callback) {
    // code here
    if (req.contains("HTTP")) {
        size_t pos = req.find("\r\n"sv);
        if (pos != std::string::npos) {
            req = req.substr(pos + 2);
        }
    }

    for (auto header : std::ranges::split_view(req, "\r\n"sv)) {
        std::string_view header_str(header);
        size_t delimeter_pos = header_str.find(':');
        if (delimeter_pos == std::string::npos) {
            continue;
        }
        std::string_view head  = header_str.substr(0, delimeter_pos);
        std::string_view value = header_str.substr(delimeter_pos + 2);
        callback(head, value);
    }
}

std::pair<std::string, std::string> findHostPort(std::string_view req) {
    // code here
    std::pair<std::string, std::string> result = {};
    iterHeaders(req, [&result](std::string_view head, std::string_view value) {
        if (head != "Host"sv) {
            return;
        }

        size_t delimeter_pos = value.find(':');
        if (delimeter_pos == std::string::npos) {
            return;
        }

        result.first  = std::string(value.substr(0, delimeter_pos));
        result.second = std::string(value.substr(delimeter_pos + 1));
    });

    return result;
}

std::optional<size_t> findContentLength(std::string_view req) {
    // code here
    std::optional<size_t> result = {};
    iterHeaders(req, [&result](std::string_view head, std::string_view value) {
        if (head != "Content-Length"sv) {
            return;
        }

        size_t val = 0;
        auto from_ch_result = std::from_chars(value.begin(), value.end(), val);
        if (from_ch_result && from_ch_result.ptr == value.end()) {
            result = val;
        }
    });

    return result;
}
