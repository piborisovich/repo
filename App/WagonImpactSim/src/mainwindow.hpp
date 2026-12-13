#pragma once
#include <QMainWindow>
#include <QTimer>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsPathItem>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QSlider>
#include <QLabel>
#include <QPushButton>

#include "physicssolver.hpp"

#include "qcustomplot.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
private slots:
    void runSimulation();
    void togglePlayPause();
    void onTimerTick();
    void onSliderMoved(int value);
    void exportToCsv();
    void onAbsorberTypeChanged(int index);

    void onPlotMousePress(QMouseEvent* event);
    void onPlotMouseMove(QMouseEvent* event);
    void onPlotMouseRelease(QMouseEvent* event);
private:
    void setupUi();
    void setupScene();
    void updateVisualsAtIndex(size_t idx);
    void updateDeltaTLabel();
    QPainterPath buildSpringPath(double x_start, double x_end, double y_center, int coils, double amplitude);
    std::vector<Sample> m_samples;
    ImpactMetrics m_metrics;
    double m_dt = 0.0002;
    double m_simTime = 0.0;
    bool m_isPlaying = false;
    // Виджеты управления
    QComboBox* m_comboType = nullptr;
    QDoubleSpinBox* m_spinMass = nullptr;
    QDoubleSpinBox* m_spinSpeed = nullptr;
    QDoubleSpinBox* m_spinStiffness = nullptr;
    QDoubleSpinBox* m_spinEta = nullptr;
    QDoubleSpinBox* m_spinMaxStroke = nullptr;
    QComboBox* m_comboSlowMo = nullptr;
    QPushButton* m_btnPlay = nullptr;
    QSlider* m_timelineSlider = nullptr;
    QLabel* m_lblMetrics = nullptr;
    QLabel* m_lblCurrentState = nullptr;
    // 2D-сцена вагона
    QGraphicsScene* m_scene = nullptr;
    QGraphicsRectItem* m_wagonItem = nullptr;
    QGraphicsPathItem* m_springItem = nullptr;
    static constexpr double WALL_X = 280.0;
    static constexpr double SPRING_LEN = 75.0;
    static constexpr double PX_PER_METER = 350.0;
    // Графики: a(t) и петля гистерезиса F(x)
    QCustomPlot* m_plotAccel = nullptr;
    QCPItemLine* m_cursorLine = nullptr;
    QCustomPlot* m_plotHysteresis = nullptr;
    QCPCurve* m_hysteresisCurve = nullptr;
    QCPItemTracer* m_hysteresisPoint = nullptr;
    QTimer* m_timer = nullptr;

    // Измерительные курсоры для дельта t
    QCPItemStraightLine* m_measLine1 = nullptr;
    QCPItemStraightLine* m_measLine2 = nullptr;
    QCPItemText* m_measLabel = nullptr;
    int m_activeCursor = 0; // 0 - не выбран, 1 - первый курсор, 2 - второй курсор


};