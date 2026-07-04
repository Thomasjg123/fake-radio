#ifndef STATION_HPP
#define STATION_HPP

#include <Eigen/Dense>

class Station {
public:
    Station(double sample_rate, double carrier_frequency);

    // Generates the next chunk of modulated samples
    Eigen::VectorXf generate_modulated_chunk(const Eigen::VectorXf& input_audio, double start_time);

    double get_carrier_frequency() const { return carrier_frequency_; }

private:
    double sample_rate_;
    double carrier_frequency_;
};

#endif // STATION_HPP
