#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QScrollBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);
    setupUI();
    socket = new QTcpSocket(this);
    connect(socket, &QTcpSocket::readyRead, this, &MainWindow::onMessageReceived);
    connect(socket, &QTcpSocket::disconnected, this, &MainWindow::onDisconnected);
}

void MainWindow::setupUI() {
    setWindowTitle("Qt Chat Client");
    setMinimumSize(600, 700);
    setStyleSheet("background-color: #1e1e2e; color: #cdd6f4;");

    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setSpacing(8);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    // 顶部连接栏
    connectLayout = new QHBoxLayout();

    usernameEdit = new QLineEdit();
    usernameEdit->setPlaceholderText("用户名");
    usernameEdit->setMaximumWidth(120);
    usernameEdit->setStyleSheet("background:#313244; border:1px solid #45475a; border-radius:6px; padding:6px; color:#cdd6f4;");

    hostEdit = new QLineEdit("127.0.0.1");
    hostEdit->setMaximumWidth(120);
    hostEdit->setStyleSheet("background:#313244; border:1px solid #45475a; border-radius:6px; padding:6px; color:#cdd6f4;");

    connectBtn = new QPushButton("连接");
    connectBtn->setStyleSheet("background:#89b4fa; color:#1e1e2e; border-radius:6px; padding:6px 16px; font-weight:bold;");

    statusLabel = new QLabel("未连接");
    statusLabel->setStyleSheet("color:#f38ba8;");

    connectLayout->addWidget(usernameEdit);
    connectLayout->addWidget(hostEdit);
    connectLayout->addWidget(connectBtn);
    connectLayout->addWidget(statusLabel);
    connectLayout->addStretch();
    mainLayout->addLayout(connectLayout);

    // 消息显示区
    scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);
    scrollArea->setStyleSheet("border:1px solid #313244; border-radius:8px; background:#181825;");

    messageContainer = new QWidget();
    messageLayout = new QVBoxLayout(messageContainer);
    messageLayout->setAlignment(Qt::AlignTop);
    messageLayout->setSpacing(6);
    messageLayout->setContentsMargins(8, 8, 8, 8);

    scrollArea->setWidget(messageContainer);
    mainLayout->addWidget(scrollArea);

    // 底部输入栏
    inputLayout = new QHBoxLayout();

    inputEdit = new QLineEdit();
    inputEdit->setPlaceholderText("输入消息，按 Enter 发送...");
    inputEdit->setStyleSheet("background:#313244; border:1px solid #45475a; border-radius:6px; padding:8px; color:#cdd6f4; font-size:14px;");

    sendBtn = new QPushButton("发送");
    sendBtn->setStyleSheet("background:#a6e3a1; color:#1e1e2e; border-radius:6px; padding:8px 20px; font-weight:bold;");

    inputLayout->addWidget(inputEdit);
    inputLayout->addWidget(sendBtn);
    mainLayout->addLayout(inputLayout);

    // 连接信号槽
    connect(connectBtn, &QPushButton::clicked, this, &MainWindow::onConnectClicked);
    connect(sendBtn, &QPushButton::clicked, this, &MainWindow::onSendClicked);
    connect(inputEdit, &QLineEdit::returnPressed, this, &MainWindow::onSendClicked);
}

void MainWindow::appendMessage(const QString& sender, const QString& msg, bool isSelf) {
    QWidget* bubble = new QWidget();
    QHBoxLayout* row = new QHBoxLayout(bubble);
    row->setContentsMargins(0, 0, 0, 0);

    QLabel* label = new QLabel();
    label->setWordWrap(true);
    label->setMaximumWidth(400);
    label->setTextFormat(Qt::PlainText);

    QString time = QDateTime::currentDateTime().toString("hh:mm");

    if (isSelf) {
        label->setText(QString("You  %1\n%2").arg(time).arg(msg));
        label->setStyleSheet("background:#89b4fa; color:#1e1e2e; border-radius:12px; padding:8px 12px;");
        row->addStretch();
        row->addWidget(label);
    } else {
        label->setText(QString("%1  %2\n%3").arg(sender).arg(time).arg(msg));
        label->setStyleSheet("background:#313244; color:#cdd6f4; border-radius:12px; padding:8px 12px;");
        row->addWidget(label);
        row->addStretch();
    }

    messageLayout->addWidget(bubble);
    scrollArea->verticalScrollBar()->setValue(scrollArea->verticalScrollBar()->maximum());
}

void MainWindow::onConnectClicked() {
    if (!connected) {
        username = usernameEdit->text().trimmed();
        if (username.isEmpty()) { username = "Guest"; }
        QString host = hostEdit->text().trimmed();
        socket->connectToHost(host, 8888);
        if (socket->waitForConnected(3000)) {
            socket->write((username + "\n").toUtf8());
            connected = true;
            connectBtn->setText("断开");
            connectBtn->setStyleSheet("background:#f38ba8; color:#1e1e2e; border-radius:6px; padding:6px 16px; font-weight:bold;");
            statusLabel->setText("已连接");
            statusLabel->setStyleSheet("color:#a6e3a1;");
            inputEdit->setEnabled(true);
            sendBtn->setEnabled(true);
        } else {
            statusLabel->setText("连接失败");
        }
    } else {
        socket->disconnectFromHost();
    }
}

void MainWindow::onSendClicked() {
    if (!connected) return;
    QString msg = inputEdit->text().trimmed();
    if (msg.isEmpty()) return;
    socket->write((msg + "\n").toUtf8());
    appendMessage(username, msg, true);
    inputEdit->clear();
}

void MainWindow::onMessageReceived() {
    while (socket->canReadLine()) {
        QString msg = QString::fromUtf8(socket->readAll()).trimmed();
        if (!msg.isEmpty()) appendMessage("", msg, false);
    }
}

void MainWindow::onDisconnected() {
    connected = false;
    connectBtn->setText("连接");
    connectBtn->setStyleSheet("background:#89b4fa; color:#1e1e2e; border-radius:6px; padding:6px 16px; font-weight:bold;");
    statusLabel->setText("已断开");
    statusLabel->setStyleSheet("color:#f38ba8;");
}

MainWindow::~MainWindow() {
    delete ui;
}