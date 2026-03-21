#include <asio.hpp>
#include <iostream>
#include <vector>
#include <string>
#include <mutex>
#include <memory>
#include <algorithm>
#include <sstream>
#include <queue>

using asio::ip::tcp;

struct Task {
    int id;
    std::string description;
    bool done;
};

std::vector<Task> tasks;
std::mutex tasks_mutex;
int next_id = 1;

std::string process_command(const std::string& cmd) {
    std::istringstream iss(cmd);
    std::string command;
    iss >> command;

    if (command == "ADD") {
        std::string task_text;
        std::getline(iss, task_text);
        if (!task_text.empty() && task_text[0] == ' ') task_text.erase(0, 1);
        if (task_text.empty()) return "ERROR\n";

        std::lock_guard<std::mutex> lock(tasks_mutex);
        tasks.push_back({next_id++, task_text, false});
        return "OK\n";
    }
    else if (command == "LIST") {
        std::lock_guard<std::mutex> lock(tasks_mutex);
        std::string response;

        for (const auto& t : tasks) {
            response += "TASK " + std::to_string(t.id) + " " + t.description +
                        (t.done ? " [done]" : "") + "\n";
        }

        response += "END\n";
        return response;
    }
    else if (command == "DONE") {
        int id;
        iss >> id;
        if (iss.fail()) return "ERROR\n";

        std::lock_guard<std::mutex> lock(tasks_mutex);
        auto it = std::find_if(tasks.begin(), tasks.end(),
                               [id](const Task& t) { return t.id == id; });

        if (it == tasks.end()) return "ERROR\n";

        it->done = true;
        return "OK\n";
    }
    else if (command == "DELETE") {
        int id;
        iss >> id;
        if (iss.fail()) return "ERROR\n";

        std::lock_guard<std::mutex> lock(tasks_mutex);
        auto it = std::find_if(tasks.begin(), tasks.end(),
                               [id](const Task& t) { return t.id == id; });

        if (it == tasks.end()) return "ERROR\n";

        tasks.erase(it);
        return "OK\n";
    }

    return "ERROR\n";
}

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(tcp::socket socket)
        : socket_(std::move(socket)) {}

    void start() {
        do_read();
    }

private:
    void do_read() {
        auto self(shared_from_this());

        asio::async_read_until(socket_, read_buffer_, '\n',
            [this, self](std::error_code ec, std::size_t length) {
                if (!ec) {
                    std::string data{
                        asio::buffers_begin(read_buffer_.data()),
                        asio::buffers_begin(read_buffer_.data()) + length
                    };

                    read_buffer_.consume(length);

                    if (!data.empty() && data.back() == '\n') data.pop_back();
                    if (!data.empty() && data.back() == '\r') data.pop_back();

                    std::cout << "Received: " << data << std::endl;

                    std::string response = process_command(data);
                    do_write(response);

                    do_read();
                } else {
                    std::cerr << "Session error: " << ec.message() << std::endl;
                }
            });
    }

    // 🔥 ОЧЕРЕДЬ ОТПРАВКИ (фикс всех багов)
    void do_write(const std::string& message) {
        auto msg = std::make_shared<std::string>(message);
        write_queue_.push(msg);

        if (writing_) return;

        write_next();
    }

    void write_next() {
        if (write_queue_.empty()) {
            writing_ = false;
            return;
        }

        writing_ = true;

        auto self(shared_from_this());
        auto msg = write_queue_.front();

        asio::async_write(socket_, asio::buffer(*msg),
            [this, self, msg](std::error_code ec, std::size_t) {
                if (!ec) {
                    write_queue_.pop();
                    write_next();
                } else {
                    std::cerr << "Write error: " << ec.message() << std::endl;
                }
            });
    }

    tcp::socket socket_;
    asio::streambuf read_buffer_;

    std::queue<std::shared_ptr<std::string>> write_queue_;
    bool writing_ = false;
};

class Server {
public:
    Server(asio::io_context& io_context, short port)
        : acceptor_(io_context, tcp::endpoint(tcp::v4(), port)) {
        do_accept();
    }

private:
    void do_accept() {
        acceptor_.async_accept(
            [this](std::error_code ec, tcp::socket socket) {
                if (!ec) {
                    std::cout << "New client connected" << std::endl;
                    std::make_shared<Session>(std::move(socket))->start();
                }
                do_accept();
            });
    }

    tcp::acceptor acceptor_;
};

int main() {
    try {
        asio::io_context io_context;
        Server server(io_context, 12345);

        std::cout << "Server started on port 12345" << std::endl;

        io_context.run();
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }

    return 0;
}
