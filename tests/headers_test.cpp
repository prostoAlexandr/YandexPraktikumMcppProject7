#include "headers.h"
#include <gtest/gtest.h>
#include <print>
#include <string_view>

using namespace std::string_literals;

const std::string_view global_test_headers{
    "GET /test?test=test HTTP/1.1\r\nHost: example.com:1234\r\nUser-Agent: "
    "Mozilla/5.0\r\nContent-Length: 5678\r\n"};

TEST(iterHeaders, Empty) {
    // code here
    const std::string_view test_headers{""};
    int counter = 0;
    iterHeaders(test_headers, [&counter](std::string_view, std::string_view) { ++counter; });
    EXPECT_EQ(counter, 0);
}

TEST(iterHeaders, SkipRequestLine) {
    // code here
    int counter = 0;
    iterHeaders(global_test_headers, [&counter](std::string_view, std::string_view) { ++counter; });
    EXPECT_EQ(counter, 3);
}

TEST(iterHeaders, SingleHeader) {
    // code here
    const std::string_view test_headers{"Host: example.com:1234\r\n"};
    int counter = 0;
    iterHeaders(test_headers, [&counter](std::string_view, std::string_view) { ++counter; });
    EXPECT_EQ(counter, 1);
}

TEST(iterHeaders, MultipleHeaders) {
    // code here
    const std::string_view test_headers{
        "Host: example.com:1234\r\nUser-Agent: Mozilla/5.0\r\nContent-Length: 5678\r\n"};
    int counter = 0;
    iterHeaders(test_headers, [&counter](std::string_view lsv, std::string_view rsv) {
        std::println("{} - {}", lsv, rsv);
        ++counter;
    });
    EXPECT_EQ(counter, 3);
}

TEST(iterHeaders, MultipleSameHeaders) {
    // code here
    const std::string_view test_headers{
        "Host: example.com:1234\r\nHost: example.com:1234\r\nHost: "
        "example.com:1234\r\nContent-Length: 5678\r\nContent-Length: 5678\r\n"};
    int counter = 0;
    iterHeaders(test_headers, [&counter](std::string_view, std::string_view) { ++counter; });
    EXPECT_EQ(counter, 2);
}

TEST(findHostPort, Simple) {
    // code here
    auto [host, port] = findHostPort(global_test_headers);
    EXPECT_EQ(host, "example.com");
    EXPECT_EQ(port, "1234");
}

TEST(findHostPort, NoHost) {
    // code here
    const std::string_view test_headers{"User-Agent: Mozilla/5.0\r\nContent-Length: 5678\r\n"};
    auto [host, port] = findHostPort(test_headers);
    EXPECT_EQ(host, "");
    EXPECT_EQ(port, "");
}

TEST(findContentLength, Simple) {
    // code here
    auto cont_length = findContentLength(global_test_headers);
    EXPECT_TRUE(cont_length.has_value());
    EXPECT_EQ(cont_length.value(), 5678u);
}

TEST(findContentLength, NoContentLength) {
    // code here
    const std::string_view test_headers{"Host: example.com:1234\r\nUser-Agent: Mozilla/5.0\r\n"};
    auto cont_length = findContentLength(test_headers);
    EXPECT_FALSE(cont_length.has_value());
}
