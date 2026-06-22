#include "headers.h"

#include <boost/asio.hpp>
#include <boost/asio/buffer.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/completion_condition.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_service.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/use_awaitable.hpp>

#include <cstddef>
#include <exception>
#include <iostream>
#include <print>
#include <stdexcept>
#include <string_view>

using boost::asio::async_read_until;
using boost::asio::awaitable;
using boost::asio::buffer;
using boost::asio::co_spawn;
using boost::asio::dynamic_buffer;
using boost::asio::io_service;
using boost::asio::transfer_at_least;
using boost::asio::use_awaitable;
using boost::asio::ip::tcp;
using namespace boost::asio;
using boost::system::error_code;

constexpr std::string_view delimiter = "\r\n\r\n";
constexpr size_t max_buffer_size = 2048;

awaitable<void> session(tcp::socket client_socket, io_service &io_service) {
    // code here
    try {
        std::string client_buffer;
        size_t header_len =
            co_await async_read_until(client_socket, dynamic_buffer(client_buffer, max_buffer_size),
                                      delimiter, use_awaitable);
        auto [host, port] = findHostPort(client_buffer);
        if (host.empty()) {
            throw std::runtime_error("Empty host");
        }
        if (port.empty()) {
            port = "80";
        }
        auto content_length = findContentLength(client_buffer);

        auto exec = co_await this_coro::executor;
        tcp::resolver resolver(exec);
        auto const resolve_res = co_await resolver.async_resolve(host, port, use_awaitable);

        tcp::socket server_socket(io_service);
        co_await async_connect(server_socket, resolve_res, use_awaitable);
        co_await async_write(server_socket, dynamic_buffer(client_buffer), use_awaitable);
        size_t bytes_left = !content_length.has_value()
                                ? 0
                                : content_length.value() - (client_buffer.size() - header_len);
        while (bytes_left > 0) {
            client_buffer.clear();
            size_t bytes_read = co_await async_read(
                client_socket, dynamic_buffer(client_buffer),
                transfer_exactly(std::min(max_buffer_size, bytes_left)), use_awaitable);
            co_await async_write(server_socket, buffer(client_buffer), transfer_exactly(bytes_read),
                                 use_awaitable);
            bytes_left -= bytes_read;
        }

        std::string server_buffer;
        header_len = co_await async_read_until(server_socket, dynamic_buffer(server_buffer),
                                               delimiter, use_awaitable);
        content_length = findContentLength(server_buffer);
        if (!content_length.has_value()) {
            throw std::runtime_error("No content length in answer");
        }
        co_await async_write(client_socket, buffer(server_buffer),
                             transfer_exactly(server_buffer.size()), use_awaitable);

        // server_buffer already contains beginning of our data
        bytes_left = content_length.value() - (server_buffer.size() - header_len);
        while (bytes_left > 0) {
            server_buffer.clear();
            size_t bytes_read = co_await async_read(
                server_socket, dynamic_buffer(server_buffer),
                transfer_exactly(std::min(bytes_left, max_buffer_size)), use_awaitable);
            co_await async_write(client_socket, buffer(server_buffer), transfer_exactly(bytes_read),
                                 use_awaitable);
            bytes_left -= bytes_read;
        }

        server_socket.close();
    } catch (const std::exception &ex) {
        std::println("{}", ex.what());
    } catch (...) {
        std::println("Exception caught");
    }

    client_socket.close();
}

class Server {
public:
    Server(io_service &io_service, short port)
        : io_service_(io_service), acceptor_(io_service, tcp::endpoint(tcp::v4(), port)),
          socket_(io_service) {
        do_accept();
    }

private:
    void do_accept() {
        acceptor_.async_accept(socket_, [this](error_code ec) {
            // code here
            if (!ec) {
                co_spawn(io_service_, session(std::move(socket_), io_service_),
                         boost::asio::detached);
                socket_ = tcp::socket(io_service_);
                do_accept();
            } else {
                throw std::runtime_error(std::format("Error accepting {}", ec.to_string()));
            }
        });
    }

    io_service &io_service_;
    tcp::acceptor acceptor_;
    tcp::socket socket_;
};

int main(int argc, char *argv[]) {
    try {
        if (argc != 2) {
            std::cerr << "Usage: proxy_server";
            std::cerr << " <listen_port>\n";
            return 1;
        }
        io_service io_service(1);
        Server server(io_service, std::atoi(argv[1]));
        io_service.run();

    } catch (const std::exception &e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
}
