#include "receiver.hpp"
#include <cmath>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Receiver::Receiver(double sample_rate, double frequency)
    : sample_rate_(sample_rate), frequency_(frequency), last_y_(4, 0.5), dc_estimate_(0.5) {}

Eigen::VectorXf Receiver::demodulate(const Eigen::VectorXf& air_buffer, double start_time) {
    size_t n = air_buffer.size();
    Eigen::VectorXf demodulated(n);
    double dt = 1.0 / sample_rate_;

    // 1. Multiply by the carrier
    for (size_t i = 0; i < n; ++i) {
        double t = start_time + static_cast<double>(i) / sample_rate_;
        double carrier = std::cos(2.0 * M_PI * frequency_ * t);
        demodulated[i] = air_buffer[i] * carrier;
    }

    // 2. Low-pass filter (4 cascaded single-pole stages)
    // 4-pole gives ~80dB attenuation at 2.5x cutoff frequency
    double cutoff = 4000.0;
    double alpha = (2.0 * M_PI * cutoff * dt) / (1.0 + 2.0 * M_PI * cutoff * dt);

    for (int stage = 0; stage < 4; ++stage) {
        for (size_t i = 0; i < n; ++i) {
            double y = alpha * demodulated[i] + (1.0 - alpha) * last_y_[stage];
            demodulated[i] = y;
            last_y_[stage] = y;
        }
    }

    // 3. Remove DC offset with tracking filter
    double dc_alpha = 0.0005;
    for (size_t i = 0; i < n; ++i) {
        dc_estimate_ += dc_alpha * (demodulated[i] - dc_estimate_);
        demodulated[i] -= static_cast<float>(dc_estimate_);
    }

    return demodulated;
}
