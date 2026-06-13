#pragma once
#include <QMainWindow>
#include <QTimer>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QtCharts/QChartView>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
#include <windows.h>
#include <pdh.h>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void updateStats();

private:
    void setupUI();
    void setupCpuChart();
    void setupMemoryChart();
    double getCpuUsage();
    double getMemoryUsage();
    double getMemoryTotal();
    double getMemoryUsed();

    Ui::MainWindow *ui;
    QTimer* timer;

    // CPU 区域
    QGroupBox* cpuGroup;
    QLabel* cpuLabel;
    QProgressBar* cpuBar;
    QChartView* cpuChartView;
    QLineSeries* cpuSeries;
    QValueAxis* cpuAxisX;
    QValueAxis* cpuAxisY;

    // 内存区域
    QGroupBox* memGroup;
    QLabel* memLabel;
    QProgressBar* memBar;
    QChartView* memChartView;
    QLineSeries* memSeries;
    QValueAxis* memAxisX;
    QValueAxis* memAxisY;

    // 系统信息
    QGroupBox* infoGroup;
    QLabel* totalMemLabel;
    QLabel* usedMemLabel;
    QLabel* freeMemLabel;
    QLabel* uptimeLabel;

    // PDH 句柄（CPU使用率）
    PDH_HQUERY cpuQuery;
    PDH_HCOUNTER cpuCounter;

    int timeCounter = 0;
    const int MAX_POINTS = 60;
};