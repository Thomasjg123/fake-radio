#include "station.hpp"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

Station::Station(double sample_rate, double carrier_frequency)
    : sample_rate_(sample_rate), carrier_frequency_(carrier_frequency) {}

Eigen::VectorXf Station::generate_modulated_chunk(const Eigen::VectorXf& input_audio, double start_time) {
    size_t n = input_audio.size();
    Eigen::VectorXf modulated(n);

    for (size_t i = 0; i < n; ++i) {
        double t = start_time + static_cast<double>(i) / sample_rate_;
        double carrier = std::cos(2.0 * M_PI * carrier_frequency_ * t);
        // AM Modulation: output = (1 + audio) * carrier
        // We assume input_audio is normalized between -1 and 1
        modulated[i] = (1.0 + input_audio[i]) * carrier;
    }

    return modulated;
}
