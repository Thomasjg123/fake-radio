#include "virtual_air.hpp"

VirtualAir::VirtualAir(int sample_rate, size_t buffer_size)
    : sample_rate_(static_cast<double>(sample_rate)),
      time_(0.0),
      buffer_size_(buffer_size),
      spectrum_buffer_(buffer_size) {
    spectrum_buffer_.setZero();
}

void VirtualAir::update_time(double dt) {
    time_ += dt;
}

void VirtualAir::fill_buffer(const Eigen::VectorXf& new_samples) {
    // For simplicity in Phase 1, we might just replace or wrap.
    // But let's follow the idea that it's a buffer of "everything in the air".
    // If new_samples is the same size, we replace.
    if (new_samples.size() == buffer_size_) {
        spectrum_buffer_ = new_samples;
    }
}

void VirtualAir::add_to_buffer(const Eigen::VectorXf& new_samples) {
    // This is a bit more complex for a real circular buffer, 
    // but for Phase 1 let's just do a simple additive mixing if sizes match.
    if (new_samples.size() == buffer_size_) {
        spectrum_buffer_ += new_samples;
    }
}
