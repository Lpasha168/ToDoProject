#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>
#include <QDebug>
#include <thread>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUi();

    networkManager = new NetworkManager();
    connect(networkManager, &NetworkManager::listReceived,
            this, &MainWindow::onListReceived);
    connect(networkManager, &NetworkManager::errorOccurred,
            this, &MainWindow::onError);
    connect(networkManager, &NetworkManager::connected,
            this, &MainWindow::onConnected);

    networkThread = std::thread([this]() { networkManager->start(); });

    autoRefreshTimer = new QTimer(this);
    autoRefreshTimer->setInterval(5000);
    connect(autoRefreshTimer, &QTimer::timeout, this, &MainWindow::onRefreshClicked);
}

MainWindow::~MainWindow() {
    networkManager->stop();
    if (networkThread.joinable())
        networkThread.join();
    delete networkManager;
}

void MainWindow::setupUi() {
    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    // Строка подключения
    QHBoxLayout* connectLayout = new QHBoxLayout();
    connectLayout->addWidget(new QLabel("Host:"));
    hostEdit = new QLineEdit("127.0.0.1");
    connectLayout->addWidget(hostEdit);
    connectLayout->addWidget(new QLabel("Port:"));
    portEdit = new QLineEdit("12345");
    connectLayout->addWidget(portEdit);
    connectButton = new QPushButton("Connect");
    connectLayout->addWidget(connectButton);
    mainLayout->addLayout(connectLayout);

    // Поле ввода задачи
    QHBoxLayout* addLayout = new QHBoxLayout();
    taskEdit = new QLineEdit();
    taskEdit->setPlaceholderText("Enter task...");
    addButton = new QPushButton("Add Task");
    addLayout->addWidget(taskEdit);
    addLayout->addWidget(addButton);
    mainLayout->addLayout(addLayout);

    // Список задач
    taskList = new QListWidget();
    mainLayout->addWidget(taskList);

    // Кнопки управления
    QHBoxLayout* btnLayout = new QHBoxLayout();
    refreshButton = new QPushButton("Refresh");
    doneButton = new QPushButton("Mark Done");
    deleteButton = new QPushButton("Delete");
    syncButton = new QPushButton("Sync Request (demo freeze)");
    btnLayout->addWidget(refreshButton);
    btnLayout->addWidget(doneButton);
    btnLayout->addWidget(deleteButton);
    btnLayout->addWidget(syncButton);
    mainLayout->addLayout(btnLayout);

    // Подключение сигналов
    connect(connectButton, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddClicked);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshClicked);
    connect(doneButton, &QPushButton::clicked, this, &MainWindow::onDoneClicked);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(syncButton, &QPushButton::clicked, this, &MainWindow::onSyncRequestClicked);

    setWindowTitle("To-Do Client");
    resize(400, 300);
}

void MainWindow::onConnectClicked() {
    qDebug() << "onConnectClicked called";
    if (hostEdit && portEdit) {
        QString host = hostEdit->text();
        quint16 port = portEdit->text().toUShort();
        qDebug() << "Connecting to" << host << ":" << port;
        networkManager->connectToHost(host, port);
    } else {
        qDebug() << "hostEdit or portEdit is null!";
    }
}

void MainWindow::onAddClicked() {
    QString task = taskEdit->text().trimmed();
    if (!task.isEmpty()) {
        networkManager->sendCommand("ADD " + task + "\n");
        taskEdit->clear();
        onRefreshClicked(); // обновить список сразу
    }
}

void MainWindow::onRefreshClicked() {
    networkManager->sendCommand("LIST\n");
}

void MainWindow::onDoneClicked() {
    auto item = taskList->currentItem();
    if (item) {
        QString text = item->text();
        int id = text.section(' ', 0, 0).toInt();
        networkManager->sendCommand("DONE " + QString::number(id) + "\n");
        onRefreshClicked();
    }
}

void MainWindow::onDeleteClicked() {
    auto item = taskList->currentItem();
    if (item) {
        QString text = item->text();
        int id = text.section(' ', 0, 0).toInt();
        networkManager->sendCommand("DELETE " + QString::number(id) + "\n");
        onRefreshClicked();
    }
}

void MainWindow::onSyncRequestClicked() {
    QMessageBox::information(this, "Demo", "Сейчас GUI замрёт на 5 секунд (блокирующий запрос).");
    asio::io_context io;
    asio::ip::tcp::socket sock(io);
    asio::ip::tcp::resolver resolver(io);
    asio::connect(sock, resolver.resolve("127.0.0.1", "12345"));

    asio::write(sock, asio::buffer("LIST\n"));

    asio::streambuf buf;
    asio::read_until(sock, buf, '\n');
    std::string response(asio::buffers_begin(buf.data()), asio::buffers_end(buf.data()));
    QMessageBox::information(this, "Sync Response", QString::fromStdString(response));
}

void MainWindow::onListReceived(const QStringList& tasks) {
    taskList->clear();
    for (const QString& t : tasks) {
        taskList->addItem(t);
    }
}

void MainWindow::onError(const QString& msg) {
    QMessageBox::critical(this, "Error", msg);
}

void MainWindow::onConnected() {
    QMessageBox::information(this, "Connected", "Connected to server");
    startAutoRefresh();
}

void MainWindow::startAutoRefresh() {
    autoRefreshTimer->start();
}
