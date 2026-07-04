#ifndef RECEIVER_HPP
#define RECEIVER_HPP

#include <Eigen/Dense>
#include <vector>

class Receiver {
public:
    Receiver(double sample_rate, double frequency);

    Eigen::VectorXf demodulate(const Eigen::VectorXf& air_buffer, double start_time);

    double get_carrier_frequency() const { return frequency_; }

private:
    double sample_rate_;
    double frequency_;
    std::vector<double> last_y_;
    double dc_estimate_;
};

#endif // RECEIVER_HPP
