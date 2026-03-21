#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QLabel>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUi();

    networkManager = new NetworkManager();

    connect(networkManager, &NetworkManager::listReceived,
            this, &MainWindow::onListReceived);

    connect(networkManager, &NetworkManager::errorOccurred,
            this, &MainWindow::onError);

    connect(networkManager, &NetworkManager::connected,
            this, &MainWindow::onConnected);

    networkThread = std::thread([this]() {
        networkManager->start();
    });

    autoRefreshTimer = new QTimer(this);
    autoRefreshTimer->setInterval(5000);

    connect(autoRefreshTimer, &QTimer::timeout,
            this, &MainWindow::onRefreshClicked);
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

    QHBoxLayout* conn = new QHBoxLayout();
    hostEdit = new QLineEdit("127.0.0.1");
    portEdit = new QLineEdit("12345");

    connectButton = new QPushButton("Connect");

    conn->addWidget(hostEdit);
    conn->addWidget(portEdit);
    conn->addWidget(connectButton);

    mainLayout->addLayout(conn);

    QHBoxLayout* add = new QHBoxLayout();
    taskEdit = new QLineEdit();
    addButton = new QPushButton("Add");

    add->addWidget(taskEdit);
    add->addWidget(addButton);

    mainLayout->addLayout(add);

    taskList = new QListWidget();
    mainLayout->addWidget(taskList);

    QHBoxLayout* btns = new QHBoxLayout();
    refreshButton = new QPushButton("Refresh");
    doneButton = new QPushButton("Done");
    deleteButton = new QPushButton("Delete");

    btns->addWidget(refreshButton);
    btns->addWidget(doneButton);
    btns->addWidget(deleteButton);

    mainLayout->addLayout(btns);

    connect(connectButton, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddClicked);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::onRefreshClicked);
    connect(doneButton, &QPushButton::clicked, this, &MainWindow::onDoneClicked);
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
}

void MainWindow::onConnectClicked() {
    networkManager->connectToHost(hostEdit->text(), portEdit->text().toUShort());
}

void MainWindow::onAddClicked() {
    QString task = taskEdit->text().trimmed();
    if (!task.isEmpty()) {
        networkManager->sendCommand("ADD " + task + "\n");
        taskEdit->clear();
    }
}

void MainWindow::onRefreshClicked() {
    networkManager->requestList(); // ✅ только так
}

void MainWindow::onDoneClicked() {
    auto item = taskList->currentItem();
    if (!item) return;

    int id = item->text().section(' ', 0, 0).toInt();
    networkManager->sendCommand("DONE " + QString::number(id) + "\n");
}

void MainWindow::onDeleteClicked() {
    auto item = taskList->currentItem();
    if (!item) return;

    int id = item->text().section(' ', 0, 0).toInt();
    networkManager->sendCommand("DELETE " + QString::number(id) + "\n");
}

void MainWindow::onListReceived(const QStringList& tasks) {
    taskList->clear();
    taskList->addItems(tasks);
}

void MainWindow::onError(const QString& msg) {
    QMessageBox::critical(this, "Error", msg);
}

void MainWindow::onConnected() {
    autoRefreshTimer->start();
}
