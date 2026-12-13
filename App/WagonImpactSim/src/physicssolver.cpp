#include "physicssolver.hpp"

#include <algorithm>


std::vector<Sample> PhysicsSolver::simulate(const SolverParams& p,
                                                   ImpactMetrics& out)
{
    std::vector<Sample> samples;
    if (p.dt <= 0.0 || p.t_max <= 0.0 || p.mass_kg <= 0.0) return samples;
    samples.reserve(static_cast<size_t>(p.t_max / p.dt) + 1);
    out = ImpactMetrics{};
    double v = p.v0_kmh / 3.6;
    double x = -0.5; // Зазор до упора 0.5 м
    double t = 0.0;
    bool in_contact = false;
    double t_start = 0.0;
    double t_end = 0.0;
    // Коэффициент жёсткости на ветви разгрузки (отдачи)
    double eta = (p.type == AbsorberType::LinearSpring) ? 0.0 : std::clamp(p.damping_ratio_eta, 0.0,
                                                                           0.95);
    double k_unload = p.stiffness_n_m * (1.0 - eta);
    while (t <= p.t_max) {
        double force_n = 0.0;
        if (x > 0.0) {
            if (!in_contact) {
                in_contact = true;
                t_start = t;
            }
            // Выбор ветви: сжатие (v >= 0) или разгрузка (v < 0)
            double k_active = (v >= 0.0) ? p.stiffness_n_m : k_unload;
            force_n = -k_active * x;
            // Если включён жёсткий упор и ход исчерпан -> добавляется упругая сила рамы
            if (p.type == AbsorberType::FrictionWithStop && x > p.max_stroke_m) {
                double overstroke = x - p.max_stroke_m;
                force_n -= p.frame_stiffness_n_m * overstroke;
            }
            out.total_impulse_kns += (std::abs(force_n) / 1000.0) * p.dt;
        } else if (in_contact) {
            in_contact = false;
            t_end = t;
        }
        double a = force_n / p.mass_kg;
        double a_g = a / G;
        double f_kn = std::abs(force_n) / 1000.0;
        out.peak_decel_g = std::max(out.peak_decel_g, std::abs(a_g));
        out.max_force_kn = std::max(out.max_force_kn, f_kn);
        out.max_compression_mm = std::max(out.max_compression_mm, x * 1000.0);
        samples.push_back({t, x, v, a_g, f_kn});
        // Полунеявный Эйлер
        v += a * p.dt;
        x += v * p.dt;
        t += p.dt;
    }
    if (t_end > t_start) {
        out.pulse_duration_ms = (t_end - t_start) * 1000.0;
    }
    // Расчёт рассеянной энергии по разности кинетических энергий до и после удара
    double v0_ms = p.v0_kmh / 3.6;
    double v_end_ms = std::abs(samples.back().v);
    double e_initial_kj = 0.5 * p.mass_kg * v0_ms * v0_ms / 1000.0;
    double e_final_kj = 0.5 * p.mass_kg * v_end_ms * v_end_ms / 1000.0;
    out.absorbed_energy_kj = std::max(0.0, e_initial_kj - e_final_kj);
    out.rebound_speed_kmh = v_end_ms * 3.6;
    return samples;
}