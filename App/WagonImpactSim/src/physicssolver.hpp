#pragma once
#include <vector>
#include <cmath>

enum class AbsorberType {
    LinearSpring       = 0, // Идеально упругая линейная пружина
    FrictionHysteresis = 1, // Фрикционный аппарат с гистерезисом
    FrictionWithStop   = 2 // Фрикционный аппарат + жёсткий упор в раму
};

struct SolverParams {
    double mass_kg = 80000.0;
    double v0_kmh = 10.0;
    double stiffness_n_m = 5.0e6; // Жёсткость при сжатии, Н/м
    double damping_ratio_eta = 0.70; // Коэффициент поглощения энергии (0..0.9)
    double max_stroke_m = 0.110; // Конструктивный ход аппарата (110 мм)
    double frame_stiffness_n_m = 1.2e8; // Жёсткость рамы после упора (120 МН/м)
    AbsorberType type = AbsorberType::FrictionWithStop;
    double dt = 0.0002; // Шаг 0.2 мс
    double t_max = 1.5;
};

struct Sample {
    double t; // Время, с
    double x; // Деформация аппарата, м
    double v; // Скорость вагона, м/с
    double a_g; // Ускорение, g
    double force_kn; // Сила реакции упора, кН
};

struct ImpactMetrics {
    double peak_decel_g = 0.0;
    double max_force_kn = 0.0;
    double max_compression_mm = 0.0;
    double pulse_duration_ms = 0.0;
    double absorbed_energy_kj = 0.0; // Поглощённая (рассеянная) энергия, кДж
    double rebound_speed_kmh = 0.0; // Скорость отскока, км/ч
    double total_impulse_kns = 0.0;
};


class PhysicsSolver {
public:
    static constexpr double G = 9.80665;
    static std::vector<Sample> simulate(const SolverParams& p, ImpactMetrics& out);
};

