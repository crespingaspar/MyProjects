#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QChart>
#include <psapi.h>

#pragma comment(lib, "pdh.lib")
#pragma comment(lib, "psapi.lib")

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow) {
    ui->setupUi(this);

    // 初始化 PDH CPU 查询
    PdhOpenQuery(NULL, 0, &cpuQuery);
    PdhAddEnglishCounter(cpuQuery, L"\\Processor(_Total)\\% Processor Time", 0, &cpuCounter);
    PdhCollectQueryData(cpuQuery);

    setupUI();

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateStats);
    timer->start(1000);
}

void MainWindow::setupUI() {
    setWindowTitle("System Monitor");
    setMinimumSize(800, 600);
    setStyleSheet("background-color:#1e1e2e; color:#cdd6f4;");

    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(16, 16, 16, 16);

    QString groupStyle = "QGroupBox { border:1px solid #45475a; border-radius:8px; margin-top:8px; padding:8px; font-weight:bold; color:#89b4fa; }"
                         "QGroupBox::title { subcontrol-origin:margin; left:10px; }";
    QString barStyle = "QProgressBar { border:1px solid #45475a; border-radius:4px; background:#313244; text-align:center; color:#cdd6f4; }"
                       "QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #89b4fa,stop:1 #cba6f7); border-radius:4px; }";

    // ── CPU 区域 ──
    cpuGroup = new QGroupBox("CPU 使用率");
    cpuGroup->setStyleSheet(groupStyle);
    QVBoxLayout* cpuLayout = new QVBoxLayout(cpuGroup);

    cpuLabel = new QLabel("CPU: 0%");
    cpuLabel->setStyleSheet("font-size:20px; font-weight:bold; color:#89b4fa;");

    cpuBar = new QProgressBar();
    cpuBar->setRange(0, 100);
    cpuBar->setValue(0);
    cpuBar->setFixedHeight(20);
    cpuBar->setStyleSheet(barStyle);

    setupCpuChart();

    cpuLayout->addWidget(cpuLabel);
    cpuLayout->addWidget(cpuBar);
    cpuLayout->addWidget(cpuChartView);
    mainLayout->addWidget(cpuGroup);

    // ── 内存区域 ──
    memGroup = new QGroupBox("内存使用率");
    memGroup->setStyleSheet(groupStyle);
    QVBoxLayout* memLayout = new QVBoxLayout(memGroup);

    memLabel = new QLabel("Memory: 0%");
    memLabel->setStyleSheet("font-size:20px; font-weight:bold; color:#a6e3a1;");

    memBar = new QProgressBar();
    memBar->setRange(0, 100);
    memBar->setValue(0);
    memBar->setFixedHeight(20);
    memBar->setStyleSheet("QProgressBar { border:1px solid #45475a; border-radius:4px; background:#313244; text-align:center; color:#cdd6f4; }"
                          "QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #a6e3a1,stop:1 #94e2d5); border-radius:4px; }");

    setupMemoryChart();

    memLayout->addWidget(memLabel);
    memLayout->addWidget(memBar);
    memLayout->addWidget(memChartView);
    mainLayout->addWidget(memGroup);

    // ── 系统信息 ──
    infoGroup = new QGroupBox("系统信息");
    infoGroup->setStyleSheet(groupStyle);
    QGridLayout* infoLayout = new QGridLayout(infoGroup);

    totalMemLabel = new QLabel("总内存: --");
    usedMemLabel  = new QLabel("已用内存: --");
    freeMemLabel  = new QLabel("可用内存: --");
    uptimeLabel   = new QLabel("运行时间: --");

    QString infoStyle = "color:#cdd6f4; font-size:13px;";
    totalMemLabel->setStyleSheet(infoStyle);
    usedMemLabel->setStyleSheet(infoStyle);
    freeMemLabel->setStyleSheet(infoStyle);
    uptimeLabel->setStyleSheet(infoStyle);

    infoLayout->addWidget(totalMemLabel, 0, 0);
    infoLayout->addWidget(usedMemLabel,  0, 1);
    infoLayout->addWidget(freeMemLabel,  1, 0);
    infoLayout->addWidget(uptimeLabel,   1, 1);
    mainLayout->addWidget(infoGroup);
}

void MainWindow::setupCpuChart() {
    cpuSeries = new QLineSeries();
    cpuSeries->setColor(QColor("#89b4fa"));
    cpuSeries->setPen(QPen(QColor("#89b4fa"), 2));

    QChart* chart = new QChart();
    chart->addSeries(cpuSeries);
    chart->setBackgroundBrush(QBrush(QColor("#181825")));
    chart->setPlotAreaBackgroundBrush(QBrush(QColor("#181825")));
    chart->setPlotAreaBackgroundVisible(true);
    chart->legend()->hide();
    chart->setMargins(QMargins(4, 4, 4, 4));

    cpuAxisX = new QValueAxis();
    cpuAxisX->setRange(0, MAX_POINTS);
    cpuAxisX->setLabelFormat("%d");
    cpuAxisX->setLabelsColor(QColor("#6c7086"));
    cpuAxisX->setGridLineColor(QColor("#313244"));
    cpuAxisX->setTitleText("时间(秒)");
    cpuAxisX->setTitleBrush(QBrush(QColor("#6c7086")));

    cpuAxisY = new QValueAxis();
    cpuAxisY->setRange(0, 100);
    cpuAxisY->setLabelFormat("%d%%");
    cpuAxisY->setLabelsColor(QColor("#6c7086"));
    cpuAxisY->setGridLineColor(QColor("#313244"));

    chart->addAxis(cpuAxisX, Qt::AlignBottom);
    chart->addAxis(cpuAxisY, Qt::AlignLeft);
    cpuSeries->attachAxis(cpuAxisX);
    cpuSeries->attachAxis(cpuAxisY);

    cpuChartView = new QChartView(chart);
    cpuChartView->setRenderHint(QPainter::Antialiasing);
    cpuChartView->setFixedHeight(160);
    cpuChartView->setStyleSheet("border:none;");
}

void MainWindow::setupMemoryChart() {
    memSeries = new QLineSeries();
    memSeries->setColor(QColor("#a6e3a1"));
    memSeries->setPen(QPen(QColor("#a6e3a1"), 2));

    QChart* chart = new QChart();
    chart->addSeries(memSeries);
    chart->setBackgroundBrush(QBrush(QColor("#181825")));
    chart->setPlotAreaBackgroundBrush(QBrush(QColor("#181825")));
    chart->setPlotAreaBackgroundVisible(true);
    chart->legend()->hide();
    chart->setMargins(QMargins(4, 4, 4, 4));

    memAxisX = new QValueAxis();
    memAxisX->setRange(0, MAX_POINTS);
    memAxisX->setLabelFormat("%d");
    memAxisX->setLabelsColor(QColor("#6c7086"));
    memAxisX->setGridLineColor(QColor("#313244"));
    memAxisX->setTitleText("时间(秒)");
    memAxisX->setTitleBrush(QBrush(QColor("#6c7086")));

    memAxisY = new QValueAxis();
    memAxisY->setRange(0, 100);
    memAxisY->setLabelFormat("%d%%");
    memAxisY->setLabelsColor(QColor("#6c7086"));
    memAxisY->setGridLineColor(QColor("#313244"));

    chart->addAxis(memAxisX, Qt::AlignBottom);
    chart->addAxis(memAxisY, Qt::AlignLeft);
    memSeries->attachAxis(memAxisX);
    memSeries->attachAxis(memAxisY);

    memChartView = new QChartView(chart);
    memChartView->setRenderHint(QPainter::Antialiasing);
    memChartView->setFixedHeight(160);
    memChartView->setStyleSheet("border:none;");
}

double MainWindow::getCpuUsage() {
    PDH_FMT_COUNTERVALUE val;
    PdhCollectQueryData(cpuQuery);
    PdhGetFormattedCounterValue(cpuCounter, PDH_FMT_DOUBLE, NULL, &val);
    return val.doubleValue;
}

double MainWindow::getMemoryUsage() {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    return ms.dwMemoryLoad;
}

double MainWindow::getMemoryTotal() {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    return ms.ullTotalPhys / (1024.0 * 1024 * 1024);
}

double MainWindow::getMemoryUsed() {
    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    return (ms.ullTotalPhys - ms.ullAvailPhys) / (1024.0 * 1024 * 1024);
}

void MainWindow::updateStats() {
    timeCounter++;

    // CPU
    double cpu = getCpuUsage();
    cpuLabel->setText(QString("CPU: %1%").arg(cpu, 0, 'f', 1));
    cpuBar->setValue((int)cpu);
    cpuSeries->append(timeCounter, cpu);
    if (timeCounter > MAX_POINTS) {
        cpuAxisX->setRange(timeCounter - MAX_POINTS, timeCounter);
    }

    // 内存
    double mem = getMemoryUsage();
    double total = getMemoryTotal();
    double used = getMemoryUsed();
    double free = total - used;

    memLabel->setText(QString("Memory: %1%").arg(mem, 0, 'f', 1));
    memBar->setValue((int)mem);
    memSeries->append(timeCounter, mem);
    if (timeCounter > MAX_POINTS) {
        memAxisX->setRange(timeCounter - MAX_POINTS, timeCounter);
    }

    // 系统信息
    totalMemLabel->setText(QString("总内存: %1 GB").arg(total, 0, 'f', 1));
    usedMemLabel->setText(QString("已用: %1 GB").arg(used, 0, 'f', 1));
    freeMemLabel->setText(QString("可用: %1 GB").arg(free, 0, 'f', 1));

    DWORD uptime = GetTickCount64() / 1000;
    int h = uptime / 3600;
    int m = (uptime % 3600) / 60;
    int s = uptime % 60;
    uptimeLabel->setText(QString("运行时间: %1h %2m %3s").arg(h).arg(m).arg(s));
}

MainWindow::~MainWindow() {
    PdhCloseQuery(cpuQuery);
    delete ui;
}