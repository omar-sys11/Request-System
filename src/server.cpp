#include <utility>
#include <boost/asio.hpp>

#include <deque>
#include <iostream>
#include <memory>
#include <set>
#include <string>

using boost::asio::ip::tcp;

namespace {
constexpr unsigned short port = 12345;
constexpr std::size_t maxFrameSize = 65536;
constexpr std::size_t maxQueuedFrames = 128;
constexpr std::size_t maxClients = 64;

class Session;
using SessionPtr = std::shared_ptr<Session>;
using Sessions = std::set<SessionPtr>;

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(tcp::socket socket, Sessions& sessions)
        : socket_(std::move(socket)), sessions_(sessions),
          incoming_(maxFrameSize + 1) {}

    void start() {
        read();
    }

    void deliver(const std::string& frame) {
        if (closed_) return;
        if (outgoing_.size() >= maxQueuedFrames) {
            close();
            return;
        }

        const bool alreadyWriting = !outgoing_.empty();
        outgoing_.push_back(frame);
        if (!alreadyWriting) write();
    }

private:
    void read() {
        auto self = shared_from_this();
        boost::asio::async_read_until(socket_, incoming_, '\n',
            [self](const boost::system::error_code& error, std::size_t length) {
                if (error || length > maxFrameSize + 1) {
                    self->close();
                    return;
                }

                std::istream input(&self->incoming_);
                std::string message;
                std::getline(input, message);
                message.push_back('\n');

                // Copy the recipients so a disconnected client can remove itself safely.
                const Sessions recipients = self->sessions_;
                for (const auto& recipient : recipients) {
                    if (recipient != self) recipient->deliver(message);
                }
                self->read();
            });
    }

    void write() {
        auto self = shared_from_this();
        boost::asio::async_write(socket_, boost::asio::buffer(outgoing_.front()),
            [self](const boost::system::error_code& error, std::size_t) {
                if (error) {
                    self->close();
                    return;
                }

                self->outgoing_.pop_front();
                if (!self->outgoing_.empty() && !self->closed_) self->write();
            });
    }

    void close() {
        if (closed_) return;
        closed_ = true;
        boost::system::error_code ignored;
        socket_.close(ignored);
        sessions_.erase(shared_from_this());
    }

    tcp::socket socket_;
    Sessions& sessions_;
    boost::asio::streambuf incoming_;
    std::deque<std::string> outgoing_;
    bool closed_ = false;
};

class Server {
public:
    explicit Server(boost::asio::io_context& io)
        : acceptor_(io, tcp::endpoint(tcp::v4(), port)) {
        accept();
    }

private:
    void accept() {
        acceptor_.async_accept([this](const boost::system::error_code& error, tcp::socket socket) {
            if (!error) {
                if (sessions_.size() < maxClients) {
                    auto session = std::make_shared<Session>(std::move(socket), sessions_);
                    sessions_.insert(session);
                    session->start();
                }
            } else {
                std::cerr << "Accept failed: " << error.message() << '\n';
            }

            if (acceptor_.is_open()) accept();
        });
    }

    tcp::acceptor acceptor_;
    Sessions sessions_;
};
}

int main() {
    try {
        boost::asio::io_context context;
        Server server(context);
        std::cout << "Request relay listening on port " << port << std::endl;
        context.run();
    } catch (const std::exception& error) {
        std::cerr << "Server error: " << error.what() << '\n';
        return 1;
    }
}
