#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include "NetworkManager.h"

QT_BEGIN_NAMESPACE
class QLineEdit;
class QListWidget;
class QPushButton;
QT_END_NAMESPACE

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
    void onSyncRequestClicked();

    void onListReceived(const QStringList& tasks);
    void onError(const QString& msg);
    void onConnected();

private:
    void setupUi();
    void startAutoRefresh();

    QLineEdit* hostEdit;
    QLineEdit* portEdit;
    QLineEdit* taskEdit;
    QListWidget* taskList;
    QPushButton* connectButton;
    QPushButton* addButton;
    QPushButton* refreshButton;
    QPushButton* doneButton;
    QPushButton* deleteButton;
    QPushButton* syncButton;

    QTimer* autoRefreshTimer;
    NetworkManager* networkManager;
    std::thread networkThread;
};

#endif
