#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include "NetworkManager.h"

class QLineEdit;
class QListWidget;
class QPushButton;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onConnectClicked();
    void onAddClicked();
    void onRefreshClicked();
    void onDoneClicked();
    void onDeleteClicked();

    void onListReceived(const QStringList& tasks);
    void onError(const QString& msg);
    void onConnected();

private:
    void setupUi();

    QLineEdit* hostEdit;
    QLineEdit* portEdit;
    QLineEdit* taskEdit;
    QListWidget* taskList;

    QPushButton* connectButton;
    QPushButton* addButton;
    QPushButton* refreshButton;
    QPushButton* doneButton;
    QPushButton* deleteButton;

    QTimer* autoRefreshTimer;
    NetworkManager* networkManager;
    std::thread networkThread;
};

#endif
