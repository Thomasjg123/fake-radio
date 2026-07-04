#ifndef VIRTUAL_AIR_HPP
#define VIRTUAL_AIR_HPP

#include <Eigen/Dense>
#include <vector>

class VirtualAir {
public:
    VirtualAir(int sample_rate, size_t buffer_size);

    void update_time(double dt);
    void fill_buffer(const Eigen::VectorXf& new_samples);
    void add_to_buffer(const Eigen::VectorXf& new_samples);

    double get_sample_rate() const { return sample_rate_; }
    double get_time() const { return time_; }
    const Eigen::VectorXf& get_buffer() const { return spectrum_buffer_; }
    size_t get_buffer_size() const { return buffer_size_; }

private:
    double sample_rate_;
    double time_;
    size_t buffer_size_;
    Eigen::VectorXf spectrum_buffer_;
};

#endif // VIRTUAL_AIR_HPP
