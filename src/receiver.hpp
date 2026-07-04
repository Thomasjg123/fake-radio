#ifndef RECEIVER_HPP
#define RECEIVER_HPP

#include <Eigen/Dense>
#include <vector>

class Biquad {
public:
    Biquad(double b0, double b1, double b2, double a1, double a2);

    float process(float x);
    void reset();

private:
    double b0_, b1_, b2_, a1_, a2_;
    double x1_, x2_, y1_, y2_;
};

class Receiver {
public:
    Receiver(double sample_rate, double frequency);

    Eigen::VectorXf demodulate(const Eigen::VectorXf& air_buffer, double start_time);

    double get_carrier_frequency() const { return frequency_; }

private:
    double sample_rate_;
    double frequency_;
    std::vector<Biquad> filters_;
};

#endif // RECEIVER_HPP
