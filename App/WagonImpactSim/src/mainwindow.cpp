#include "mainwindow.hpp"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QGraphicsView>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QPen>
#include <QBrush>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setupUi();
    setupScene();
    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, &MainWindow::onTimerTick);
    onAbsorberTypeChanged(m_comboType->currentIndex());
    runSimulation();
}
void MainWindow::setupUi() {
    setWindowTitle("Симуляция ударного импульса вагона (Гистерезис + Экспорт CSV)");
    resize(1240, 740);
    auto* central = new QWidget(this);
    auto* mainLayout = new QHBoxLayout(central);
    // --- Левая панель параметров ---
    auto* ctrlBox = new QGroupBox("Параметры расчёта", central);
    ctrlBox->setFixedWidth(315);
    auto* form = new QFormLayout(ctrlBox);
    m_comboType = new QComboBox();
    m_comboType->addItem("Линейная пружина", static_cast<int>(AbsorberType::LinearSpring));
    m_comboType->addItem("Фрикционный (гистерезис)", static_cast<int>(AbsorberType::FrictionHysteresis));
    m_comboType->addItem("Фрикционный + упор рамы", static_cast<int>(AbsorberType::FrictionWithStop));
    m_comboType->setCurrentIndex(2);
    m_spinMass = new QDoubleSpinBox();
    m_spinMass->setRange(10.0, 200.0);
    m_spinMass->setValue(80.0);
    m_spinMass->setSuffix(" т");
    m_spinSpeed = new QDoubleSpinBox();
    m_spinSpeed->setRange(1.0, 50.0);
    m_spinSpeed->setValue(12.0);
    m_spinSpeed->setSuffix(" км/ч");
    m_spinStiffness = new QDoubleSpinBox();
    m_spinStiffness->setRange(0.5, 100.0);
    m_spinStiffness->setValue(6.0);
    m_spinStiffness->setSuffix(" МН/м");
    m_spinEta = new QDoubleSpinBox();
    m_spinEta->setRange(0.0, 0.90);
    m_spinEta->setSingleStep(0.05);
    m_spinEta->setValue(0.70);
    m_spinMaxStroke = new QDoubleSpinBox();
    m_spinMaxStroke->setRange(20.0, 300.0);
    m_spinMaxStroke->setValue(110.0);
    m_spinMaxStroke->setSuffix(" мм");
    m_comboSlowMo = new QComboBox();
    m_comboSlowMo->addItem("1.0x (Реальное время)", 1.0);
    m_comboSlowMo->addItem("0.2x (Замедление 5x)", 0.2);
    m_comboSlowMo->addItem("0.05x (Детальный)", 0.05);
    m_comboSlowMo->setCurrentIndex(1);
    auto* btnRecalc = new QPushButton("Пересчитать и запустить");
    m_btnPlay = new QPushButton("Пауза");
    auto* btnExport = new QPushButton("Экспорт в CSV...");
    m_lblMetrics = new QLabel();
    m_lblMetrics->setWordWrap(true);
    m_lblMetrics->setStyleSheet("background:#f4f6f8; padding:8px; border-radius:4px;");
    m_lblCurrentState = new QLabel();
    m_lblCurrentState->setWordWrap(true);
    form->addRow("Тип аппарата:", m_comboType);
    form->addRow("Масса вагона:", m_spinMass);
    form->addRow("Скорость v0:", m_spinSpeed);
    form->addRow("Жёсткость k:", m_spinStiffness);
    form->addRow("Поглощение eta:", m_spinEta);
    form->addRow("Ход до упора:", m_spinMaxStroke);
    form->addRow("Масштаб времени:", m_comboSlowMo);
    form->addRow(btnRecalc);
    form->addRow(m_btnPlay);
    form->addRow(btnExport);
    form->addRow(new QLabel("<b>Итоговые параметры импульса:</b>"));
    form->addRow(m_lblMetrics);
    form->addRow(new QLabel("<b>Текущий кадр:</b>"));
    form->addRow(m_lblCurrentState);
    // --- Правая панель: Сцена + Таймлайн + 2 Графика ---
    auto* rightLayout = new QVBoxLayout();
    auto* view = new QGraphicsView();
    view->setRenderHint(QPainter::Antialiasing);
    view->setFixedHeight(190);
    m_scene = new QGraphicsScene(-350, -85, 700, 170, this);
    view->setScene(m_scene);
    m_timelineSlider = new QSlider(Qt::Horizontal);
    auto* plotsLayout = new QHBoxLayout();
    // График 1: Ускорение a(t)
    m_plotAccel = new QCustomPlot();
    m_plotAccel->addGraph();
    m_plotAccel->graph(0)->setPen(QPen(Qt::red, 2));
    m_plotAccel->xAxis->setLabel("Время t, с");
    m_plotAccel->yAxis->setLabel("Ускорение a(t), g");
    m_plotAccel->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    m_cursorLine = new QCPItemLine(m_plotAccel);
    m_cursorLine->setPen(QPen(QColor(30, 120, 220), 1.5, Qt::DashLine));
    // График 2: Силовая характеристика F(x) (петля гистерезиса)
    m_plotHysteresis = new QCustomPlot();
    m_hysteresisCurve = new QCPCurve(m_plotHysteresis->xAxis, m_plotHysteresis->yAxis);
    m_hysteresisCurve->setPen(QPen(QColor(0, 140, 90), 2));
    m_hysteresisCurve->setBrush(QBrush(QColor(0, 140, 90, 35)));
    m_plotHysteresis->xAxis->setLabel("Сжатие аппарата x, мм");
    m_plotHysteresis->yAxis->setLabel("Сила на упоре F, кН");
    m_plotHysteresis->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    // Бегущая точка на петле гистерезиса
    m_hysteresisPoint = new QCPItemTracer(m_plotHysteresis);
    m_hysteresisPoint->setStyle(QCPItemTracer::tsCircle);
    m_hysteresisPoint->setPen(QPen(Qt::red, 2));
    m_hysteresisPoint->setBrush(Qt::yellow);
    m_hysteresisPoint->setSize(8);
    plotsLayout->addWidget(m_plotAccel, 3);
    plotsLayout->addWidget(m_plotHysteresis, 2);
    rightLayout->addWidget(view);
    rightLayout->addWidget(m_timelineSlider);
    rightLayout->addLayout(plotsLayout, 1);
    mainLayout->addWidget(ctrlBox);
    mainLayout->addLayout(rightLayout, 1);
    setCentralWidget(central);

    // Первая измерительная линия (зелёная)
    m_measLine1 = new QCPItemStraightLine(m_plotAccel);
    m_measLine1->setPen(QPen(QColor(0, 160, 80), 1.8, Qt::DashLine));
    m_measLine1->point1->setCoords(0.20, 0.0);
    m_measLine1->point2->setCoords(0.20, 1.0);

    // Вторая измерительная линия (фиолетовая)
    m_measLine2 = new QCPItemStraightLine(m_plotAccel);
    m_measLine2->setPen(QPen(QColor(150, 50, 200), 1.8, Qt::DashLine));
    m_measLine2->point1->setCoords(0.45, 0.0);
    m_measLine2->point2->setCoords(0.45, 1.0);

    // Текстовая метка с расчётом Δt в правом верхнем углу графика
    m_measLabel = new QCPItemText(m_plotAccel);
    m_measLabel->setPositionAlignment(Qt::AlignTop | Qt::AlignRight);
    m_measLabel->position->setType(QCPItemPosition::ptAxisRectRatio);
    m_measLabel->position->setCoords(0.98, 0.04);
    m_measLabel->setBrush(QBrush(QColor(255, 255, 255, 220)));
    m_measLabel->setPen(QPen(Qt::gray));
    m_measLabel->setPadding(QMargins(6, 4, 6, 4));

    updateDeltaTLabel();

    // Подключаем события мыши для перетаскивания курсоров
    connect(m_plotAccel, &QCustomPlot::mousePress, this, &MainWindow::onPlotMousePress);
    connect(m_plotAccel, &QCustomPlot::mouseMove, this, &MainWindow::onPlotMouseMove);
    connect(m_plotAccel, &QCustomPlot::mouseRelease, this, &MainWindow::onPlotMouseRelease);

    connect(m_comboType, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &MainWindow::onAbsorberTypeChanged);
    connect(btnRecalc, &QPushButton::clicked, this, &MainWindow::runSimulation);
    connect(m_btnPlay, &QPushButton::clicked, this, &MainWindow::togglePlayPause);
    connect(btnExport, &QPushButton::clicked, this, &MainWindow::exportToCsv);
    connect(m_timelineSlider, &QSlider::sliderMoved, this, &MainWindow::onSliderMoved);
}
void MainWindow::onAbsorberTypeChanged(int index) {
    auto type = static_cast<AbsorberType>(m_comboType->itemData(index).toInt());
    m_spinEta->setEnabled(type != AbsorberType::LinearSpring);
    m_spinMaxStroke->setEnabled(type == AbsorberType::FrictionWithStop);
}

void MainWindow::onPlotMousePress(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) return;

    double clickX = event->pos().x();
    double line1Px = m_plotAccel->xAxis->coordToPixel(m_measLine1->point1->coords().x());
    double line2Px = m_plotAccel->xAxis->coordToPixel(m_measLine2->point1->coords().x());

    if (std::abs(clickX - line1Px) < 8.0) {
        m_activeCursor = 1;
        m_plotAccel->setInteractions(QCP::iRangeZoom); // Временно отключаем сдвиг графика
    } else if (std::abs(clickX - line2Px) < 8.0) {
        m_activeCursor = 2;
        m_plotAccel->setInteractions(QCP::iRangeZoom);
    }
}

void MainWindow::onPlotMouseMove(QMouseEvent *event)
{
    if (m_activeCursor == 0) return;

    double tCoord = m_plotAccel->xAxis->pixelToCoord(event->pos().x());
    tCoord = std::clamp(tCoord, 0.0, m_samples.empty() ? 1.5 : m_samples.back().t);

    if (m_activeCursor == 1) {
        m_measLine1->point1->setCoords(tCoord, 0.0);
        m_measLine1->point2->setCoords(tCoord, 1.0);
    } else if (m_activeCursor == 2) {
        m_measLine2->point1->setCoords(tCoord, 0.0);
        m_measLine2->point2->setCoords(tCoord, 1.0);
    }

    updateDeltaTLabel();
    m_plotAccel->replot();
}

void MainWindow::onPlotMouseRelease(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_activeCursor != 0) {
        m_activeCursor = 0;
        m_plotAccel->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom); // Возвращаем сдвиг графика
    }
}
void MainWindow::setupScene() {
    m_scene->addLine(-340, 45, 340, 45, QPen(Qt::darkGray, 3));
    m_scene->addRect(WALL_X, -50, 30, 95, QPen(Qt::black, 2), QBrush(QColor(90, 90, 95)));
    m_springItem = m_scene->addPath(QPainterPath(), QPen(QColor(210, 90, 20), 2.5));
    m_wagonItem = m_scene->addRect(-220, -35, 220, 70, QPen(Qt::black, 2), QBrush(QColor(65, 130, 190)));
    m_scene->addEllipse(-195, 32, 24, 24, QPen(Qt::black, 2), QBrush(Qt::darkGray))->setParentItem(m_wagonItem);
    m_scene->addEllipse(-55, 32, 24, 24, QPen(Qt::black, 2), QBrush(Qt::darkGray))->setParentItem(m_wagonItem);
}
void MainWindow::runSimulation() {
    SolverParams p;
    p.mass_kg = m_spinMass->value() * 1000.0;
    p.v0_kmh = m_spinSpeed->value();
    p.stiffness_n_m = m_spinStiffness->value() * 1e6;
    p.damping_ratio_eta = m_spinEta->value();
    p.max_stroke_m = m_spinMaxStroke->value() / 1000.0;
    p.type = static_cast<AbsorberType>(m_comboType->currentData().toInt());
    p.dt = m_dt;
    p.t_max = 1.5;
    m_samples = PhysicsSolver::simulate(p, m_metrics);
    if (m_samples.empty()) return;
    m_lblMetrics->setText(QString(
                              "Пик замедления: <b>%1 g</b><br>"
                              "Макс. сила: <b>%2 кН</b><br>"
                              "Макс. сжатие: <b>%3 мм</b><br>"
                              "Длительность: <b>%4 мс</b><br>"
                              "Поглощено энергии: <b>%5 кДж</b><br>"
                              "Скорость отскока: <b>%6 км/ч</b><br>"
                              "Импульс силы: <b>%7 кН*с</b>")
                              .arg(m_metrics.peak_decel_g, 0, 'f', 2)
                              .arg(m_metrics.max_force_kn, 0, 'f', 1)
                              .arg(m_metrics.max_compression_mm, 0, 'f', 1)
                              .arg(m_metrics.pulse_duration_ms, 0, 'f', 1)
                              .arg(m_metrics.absorbed_energy_kj, 0, 'f', 1)
                              .arg(m_metrics.rebound_speed_kmh, 0, 'f', 2)
                              .arg(m_metrics.total_impulse_kns, 0, 'f', 1)
                          );
    QVector<double> tVec, aVec, xContactMm, fContactKn;
    tVec.reserve(static_cast<int>(m_samples.size()));
    aVec.reserve(static_cast<int>(m_samples.size()));
    for (const auto& s : m_samples) {
        tVec.push_back(s.t);
        aVec.push_back(s.a_g);
        if (s.x >= 0.0) {
            xContactMm.push_back(s.x * 1000.0);
            fContactKn.push_back(s.force_kn);
        }
    }
    // График a(t)
    m_plotAccel->graph(0)->setData(tVec, aVec);
    m_plotAccel->xAxis->setRange(0.0, m_samples.back().t);
    m_plotAccel->yAxis->setRange(-std::max(0.5, m_metrics.peak_decel_g * 1.15), 0.5);
    // График F(x)
    m_hysteresisCurve->setData(xContactMm, fContactKn);
    m_plotHysteresis->xAxis->setRange(0.0, std::max(10.0, m_metrics.max_compression_mm * 1.15));
    m_plotHysteresis->yAxis->setRange(0.0, std::max(50.0, m_metrics.max_force_kn * 1.15));
    m_timelineSlider->setRange(0, static_cast<int>(m_samples.size()) - 1);
    m_simTime = 0.0;
    m_isPlaying = true;
    m_btnPlay->setText("Пауза");
    m_timer->start();
    updateVisualsAtIndex(0);
}
void MainWindow::exportToCsv() {
    if (m_samples.empty()) return;
    QString fileName = QFileDialog::getSaveFileName(
        this, "Сохранить результаты симуляции", "wagon_impact.csv", "CSV Files (*.csv)");
    if (fileName.isEmpty()) return;
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи.");
        return;
    }
    QTextStream out(&file);
    out << "time_s;displacement_mm;velocity_kmh;accel_g;force_kN\n";
    for (const auto& s : m_samples) {
        out << QString::number(s.t, 'f', 5) << ";"
            << QString::number(s.x * 1000.0, 'f', 3) << ";"
            << QString::number(s.v * 3.6, 'f', 3) << ";"
            << QString::number(s.a_g, 'f', 4) << ";"
            << QString::number(s.force_kn, 'f', 3) << "\n";
    }
    QMessageBox::information(this, "Готово", "Данные успешно экспортированы в CSV.");
}
void MainWindow::togglePlayPause() {
    m_isPlaying = !m_isPlaying;
    if (m_isPlaying) {
        if (m_simTime >= m_samples.back().t) m_simTime = 0.0;
        m_btnPlay->setText("Пауза");
        m_timer->start();
    } else {
        m_btnPlay->setText("Продолжить");
        m_timer->stop();
    }
}
void MainWindow::onTimerTick() {
    if (m_samples.empty() || !m_isPlaying) return;
    double slowMoFactor = m_comboSlowMo->currentData().toDouble();
    m_simTime += 0.016 * slowMoFactor;
    size_t idx = static_cast<size_t>(m_simTime / m_dt);
    if (idx >= m_samples.size()) {
        idx = m_samples.size() - 1;
        m_isPlaying = false;
        m_btnPlay->setText("Повтор");
        m_timer->stop();
    }
    m_timelineSlider->blockSignals(true);
    m_timelineSlider->setValue(static_cast<int>(idx));
    m_timelineSlider->blockSignals(false);
    updateVisualsAtIndex(idx);
}
void MainWindow::onSliderMoved(int value) {
    if (m_samples.empty()) return;
    size_t idx = static_cast<size_t>(value);
    m_simTime = m_samples[idx].t;
    updateVisualsAtIndex(idx);
}
void MainWindow::updateVisualsAtIndex(size_t idx) {
    const Sample& s = m_samples[idx];
    double springFreeEnd = WALL_X - SPRING_LEN;
    double wagonRightX = springFreeEnd + (s.x * PX_PER_METER);
    m_wagonItem->setPos(wagonRightX, 0.0);
    double currentSpringLeft = (s.x > 0.0) ? wagonRightX : springFreeEnd;
    m_springItem->setPath(buildSpringPath(currentSpringLeft, WALL_X, 0.0, 8, 14.0));
    // Курсор на графике a(t)
    m_cursorLine->start->setCoords(s.t, -500.0);
    m_cursorLine->end->setCoords(s.t, 500.0);
    m_plotAccel->replot(QCustomPlot::rpQueuedReplot);
    // Точка на петле гистерезиса F(x)
    m_hysteresisPoint->position->setCoords(std::max(0.0, s.x * 1000.0), s.force_kn);
    m_plotHysteresis->replot(QCustomPlot::rpQueuedReplot);
    m_lblCurrentState->setText(QString(
                                   "t = %1 с | v = %2 км/ч<br>"
                                   "x = %3 мм | a = %4 g | F = %5 кН")
                                   .arg(s.t, 0, 'f', 3)
                                   .arg(s.v * 3.6, 0, 'f', 2)
                                   .arg(s.x * 1000.0, 0, 'f', 1)
                                   .arg(s.a_g, 0, 'f', 2)
                                   .arg(s.force_kn, 0, 'f', 1)
                               );
}

void MainWindow::updateDeltaTLabel()
{
    double t1 = m_measLine1->point1->coords().x();
    double t2 = m_measLine2->point1->coords().x();
    double dt_ms = std::abs(t2 - t1) * 1000.0;

    m_measLabel->setText(QString("t1 = %1 с | t2 = %2 с\nΔt = %3 мс")
                             .arg(t1, 0, 'f', 4)
                             .arg(t2, 0, 'f', 4)
                             .arg(dt_ms, 0, 'f', 1));
}
QPainterPath MainWindow::buildSpringPath(double x_start, double x_end, double y_center, int coils, double
                                                                                                       amplitude) {
    QPainterPath path;
    path.moveTo(x_start, y_center);
    double len = x_end - x_start;
    if (len <= 4.0) {
        path.lineTo(x_end, y_center);
        return path;
    }
    double step = len / (coils * 2);
    for (int i = 1; i < coils * 2; ++i) {
        double px = x_start + i * step;
        double py = y_center + ((i % 2 == 1) ? -amplitude : amplitude);
        path.lineTo(px, py);
    }
    path.lineTo(x_end, y_center);
    return path;
}
