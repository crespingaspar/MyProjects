#pragma once
#include <QMainWindow>
#include <QTcpSocket>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QWidget>
#include <QDateTime>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onConnectClicked();
    void onSendClicked();
    void onMessageReceived();
    void onDisconnected();

private:
    void appendMessage(const QString& sender, const QString& msg, bool isSelf = false);
    void setupUI();

    Ui::MainWindow *ui;
    QTcpSocket* socket;

    // UI 组件
    QWidget* centralWidget;
    QVBoxLayout* mainLayout;

    // 顶部连接栏
    QHBoxLayout* connectLayout;
    QLineEdit* usernameEdit;
    QLineEdit* hostEdit;
    QPushButton* connectBtn;
    QLabel* statusLabel;

    // 消息显示区
    QScrollArea* scrollArea;
    QWidget* messageContainer;
    QVBoxLayout* messageLayout;

    // 底部输入栏
    QHBoxLayout* inputLayout;
    QLineEdit* inputEdit;
    QPushButton* sendBtn;

    QString username;
    bool connected = false;
};