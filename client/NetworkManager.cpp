#include "NetworkManager.h"
#include <iostream>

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
}

NetworkManager::~NetworkManager() {
    stop();
}

void NetworkManager::start() {
    io_context.run();
}

void NetworkManager::stop() {
    if (!stopped) {
        work_guard.reset();
        io_context.stop();
        stopped = true;
    }
}

void NetworkManager::connectToHost(const QString& host, unsigned short port) {
    do_connect(host.toStdString(), std::to_string(port));
}

void NetworkManager::do_connect(const std::string& host, const std::string& port) {
    resolver.async_resolve(host, port,
                           [this](std::error_code ec, asio::ip::tcp::resolver::results_type endpoints) {
                               if (!ec) {
                                   asio::async_connect(socket, endpoints,
                                                       [this](std::error_code ec, asio::ip::tcp::endpoint) {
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

    asio::post(io_context, [this]() {
        do_write();
    });
}

// ✅ безопасный LIST
void NetworkManager::requestList() {
    if (listRequestInProgress) return;

    listRequestInProgress = true;
    sendCommand("LIST\n");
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

    auto data_ptr = std::make_shared<std::string>(std::move(data));
    write_in_progress = true;

    asio::async_write(socket, asio::buffer(*data_ptr),
                      [this, data_ptr](std::error_code ec, std::size_t) {
                          write_in_progress = false;

                          if (!ec) {
                              do_write();
                          } else {
                              emit errorOccurred(QString("Write error: ") + ec.message().c_str());
                          }
                      });
}

void NetworkManager::do_read() {
    asio::async_read_until(socket, read_buffer, '\n',
                           [this](std::error_code ec, std::size_t length) {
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

    if (collectingList) {
        if (line == "END") {
            emit listReceived(currentTasks);

            currentTasks.clear();
            collectingList = false;
            listRequestInProgress = false; // ✅ КРИТИЧЕСКИЙ ФИКС
        }
        else if (line.rfind("TASK ", 0) == 0) {
            currentTasks.append(QString::fromStdString(line.substr(5)));
        }
        else {
            currentTasks.clear();
            collectingList = false;
            listRequestInProgress = false;
        }
    }
    else {
        if (line.rfind("TASK ", 0) == 0) {
            collectingList = true;
            currentTasks.clear();
            currentTasks.append(QString::fromStdString(line.substr(5)));
        }
        else if (line == "END") {
            emit listReceived(QStringList());
            listRequestInProgress = false;
        }
        else if (line == "OK") {
            // ничего
        }
    }
}
