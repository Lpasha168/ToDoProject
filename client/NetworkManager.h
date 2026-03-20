#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <asio.hpp>
#include <thread>
#include <queue>
#include <mutex>
#include <iostream>
#include <memory>

class NetworkManager : public QObject {
    Q_OBJECT
public:
    explicit NetworkManager(QObject *parent = nullptr);
    ~NetworkManager();

    void start();
    void stop();
    void connectToHost(const QString& host, unsigned short port);
    void sendCommand(const QString& cmd);

signals:
    void connected();
    void disconnected();
    void listReceived(const QStringList& tasks);
    void errorOccurred(const QString& msg);

private:
    void do_connect(const std::string& host, const std::string& port);
    void do_read();
    void do_write();
    void processResponse(const std::string& line);
    bool collectingList = false;
    QStringList currentTasks;

    asio::io_context io_context;
#if ASIO_VERSION >= 101200
    asio::executor_work_guard<asio::io_context::executor_type> work_guard;
#else
    std::unique_ptr<asio::io_context::work> work_guard;
#endif

    asio::ip::tcp::socket socket;
    asio::ip::tcp::resolver resolver;
    asio::streambuf read_buffer;
    std::thread network_thread;

    std::queue<std::string> write_queue;
    std::mutex queue_mutex;
    bool write_in_progress = false;

    bool stopped = false;
};

#endif
