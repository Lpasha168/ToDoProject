#include "NetworkManager.h"

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent),
    socket(io_context),
    resolver(io_context)
#if ASIO_VERSION >= 101200
    , work_guard(asio::make_work_guard(io_context))
#else
    , work_guard(std::make_unique<asio::io_context::work>(io_context))
#endif
{
    std::cout << "NetworkManager created" << std::endl;
    collectingList = false;
}

NetworkManager::~NetworkManager() {
    stop();
}

void NetworkManager::start() {
    std::cout << "NetworkManager::start() - io_context.run() starting" << std::endl;
    io_context.run();
    std::cout << "NetworkManager::start() - io_context.run() finished" << std::endl;
}

void NetworkManager::stop() {
    if (!stopped) {
#if ASIO_VERSION >= 101200
        work_guard.reset();
#else
        work_guard.reset();
#endif
        io_context.stop();
        stopped = true;
    }
}

void NetworkManager::connectToHost(const QString& host, unsigned short port) {
    std::cout << "connectToHost called: " << host.toStdString() << ":" << port << std::endl;
    do_connect(host.toStdString(), std::to_string(port));
}

void NetworkManager::do_connect(const std::string& host, const std::string& port) {
    std::cout << "do_connect called" << std::endl;
    auto self = this;
    resolver.async_resolve(host, port,
                           [this, self](std::error_code ec, asio::ip::tcp::resolver::results_type endpoints) {
                               std::cout << "async_resolve callback, ec: " << ec.message() << std::endl;
                               if (!ec) {
                                   asio::async_connect(socket, endpoints,
                                                       [this, self](std::error_code ec, asio::ip::tcp::endpoint) {
                                                           std::cout << "async_connect callback, ec: " << ec.message() << std::endl;
                                                           if (!ec) {
                                                               emit connected();
                                                               do_read();
                                                           } else {
                                                               emit errorOccurred(QString("Connect error: ") + ec.message().c_str());
                                                           }
                                                       });
                               } else {
                                   emit errorOccurred(QString("Resolve error: ") + ec.message().c_str());
                               }
                           });
}

void NetworkManager::sendCommand(const QString& cmd) {
    std::string data = cmd.toStdString();
    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        write_queue.push(data);
    }
    do_write();
}

void NetworkManager::do_write() {
    if (write_in_progress) return;
    std::string data;
    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        if (write_queue.empty()) return;
        data = write_queue.front();
        write_queue.pop();
    }
    std::cout << "Sending: " << data << std::endl;

    auto data_ptr = std::make_shared<std::string>(std::move(data));

    write_in_progress = true;
    asio::async_write(socket, asio::buffer(*data_ptr),
                      [this, self = this, data_ptr](std::error_code ec, std::size_t /*length*/) {
                          std::cout << "async_write callback, ec: " << ec.message() << std::endl;
                          if (!ec) {
                              write_in_progress = false;
                              do_write();
                          } else {
                              emit errorOccurred(QString("Write error: ") + ec.message().c_str());
                              write_in_progress = false;
                          }
                      });
}

void NetworkManager::do_read() {
    std::cout << "do_read: starting async_read_until" << std::endl;
    asio::async_read_until(socket, read_buffer, '\n',
                           [this, self = this](std::error_code ec, std::size_t length) {
                               std::cout << "async_read_until callback, ec: " << ec.message() << ", length: " << length << std::endl;
                               if (!ec) {
                                   std::string line{
                                       asio::buffers_begin(read_buffer.data()),
                                       asio::buffers_begin(read_buffer.data()) + length
                                   };
                                   read_buffer.consume(length);
                                   if (!line.empty() && line.back() == '\n') line.pop_back();
                                   if (!line.empty() && line.back() == '\r') line.pop_back();

                                   processResponse(line);
                                   do_read();
                               } else {
                                   emit errorOccurred(QString("Read error: ") + ec.message().c_str());
                                   socket.close();
                               }
                           });
}

void NetworkManager::processResponse(const std::string& line) {
    std::cout << "Response line: " << line << std::endl;

    if (line == "END") {
        if (collectingList) {
            emit listReceived(currentTasks);
            currentTasks.clear();
            collectingList = false;
        }
    } else if (line.substr(0, 5) == "TASK ") {
        collectingList = true;
        QString taskLine = QString::fromStdString(line.substr(5));
        currentTasks.append(taskLine);
    } else if (line == "OK") {
        // OK можно игнорировать
    } else {
        // Просто предупреждение, не показываем пользователю
        std::cout << "Warning: unknown response line (ignored): " << line << std::endl;
    }
}
