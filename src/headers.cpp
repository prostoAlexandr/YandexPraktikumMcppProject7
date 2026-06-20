#include "headers.h"

#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <unordered_set>

using namespace std::string_view_literals;

using Callback = std::function<void(std::string_view, std::string_view)>;

std::unordered_set<std::string> headers;

void iterHeaders(std::string_view req, Callback &&callback) {
    // code here
    headers.clear();

    if (req.contains("HTTP")) {
        size_t pos = req.find("\r\n"sv);
        if (pos != std::string::npos) {
            req = req.substr(pos + 1);
        }
    }

    for (auto header_pair : std::ranges::split_view(req, "\r\n"sv)) {
        auto pair = std::ranges::split_view(std::string_view(header_pair), ": "sv) |
                    std::ranges::to<std::vector>();

        if (pair.size() < 2) {
            continue;
        }
        std::string_view head(pair[0]);
        std::string_view value(pair[1]);
        if (headers.contains(std::string(head))) {
            continue;
        }
        callback(head, value);
        headers.emplace(head);
    }
}

auto get_header_parts = [](std::string_view sv) {
    return std::ranges::split_view(sv, ": "sv) |
           std::views::transform([](auto &&range) { return std::string_view(range); }) |
           std::ranges::to<std::vector<std::string_view>>();
};

std::pair<std::string, std::string> findHostPort(std::string_view req) {
    // code here
    size_t pos = req.find("Host");
    if (pos == std::string::npos) {
        return {};
    }
    req = req.substr(pos);

    pos = req.find("\r\n"sv);
    if (pos != std::string::npos) {
        req = req.substr(0, pos);
    }

    auto header_parts = get_header_parts(req);
    if (header_parts.size() < 2) {
        return {};
    }

    auto host_port = std::ranges::split_view(header_parts[1], ':') |
                     std::views::transform([](auto &&range) { return std::string_view(range); }) |
                     std::ranges::to<std::vector<std::string>>();
    if (host_port.size() < 2) {
        return {};
    }
    return {host_port[0], host_port[1]};
}

std::optional<size_t> findContentLength(std::string_view req) {
    // code here
    size_t pos = req.find("Content-Length");
    if (pos == std::string::npos) {
        return {};
    }
    req = req.substr(pos);

    pos = req.find("\r\n"sv);
    if (pos != std::string::npos) {
        req = req.substr(0, pos);
    }

    auto header_parts = get_header_parts(req);
    if (header_parts.size() < 2) {
        return {};
    }

    size_t val = 0;
    std::string val_str{header_parts[1]};
    if (std::from_chars(val_str.c_str(), val_str.c_str() + val_str.size(), val)) {
        return val;
    }
    return {};
}
