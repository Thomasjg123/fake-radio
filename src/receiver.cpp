#include "receiver.hpp"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ---------------------------------------------------------------------------
// Biquad section
// ---------------------------------------------------------------------------
Biquad::Biquad(double b0, double b1, double b2, double a1, double a2)
    : b0_(b0), b1_(b1), b2_(b2), a1_(a1), a2_(a2),
      x1_(0.0), x2_(0.0), y1_(0.0), y2_(0.0) {}

float Biquad::process(float x) {
    double y = b0_ * x + b1_ * x1_ + b2_ * x2_ - a1_ * y1_ - a2_ * y2_;
    x2_ = x1_;
    x1_ = x;
    y2_ = y1_;
    y1_ = y;
    return static_cast<float>(y);
}

void Biquad::reset() {
    x1_ = x2_ = y1_ = y2_ = 0.0;
}

// ---------------------------------------------------------------------------
// 8th-order Butterworth LPF, fc = 4500 Hz, fs = 44100 Hz
// Designed via bilinear transform (pre-warped).
// Coefficients: (b0, b1, b2, a1, a2)
// ---------------------------------------------------------------------------
static const double LPF_COEFFS[4][5] = {
    {8.891776808128737e-02, 1.778355361625747e-01, 8.891776808128737e-02,
     -1.435343375245157e+00, 7.910144475703065e-01},
    {7.452807548815325e-02, 1.490561509763065e-01, 7.452807548815325e-02,
     -1.203059655342430e+00, 5.011719572950432e-01},
    {6.631435080027281e-02, 1.326287016005456e-01, 6.631435080027281e-02,
     -1.070470684979848e+00, 3.357280881809390e-01},
    {6.258166035754580e-02, 1.251633207150916e-01, 6.258166035754580e-02,
     -1.010216220496313e+00, 2.605428619264961e-01},
};

// ---------------------------------------------------------------------------
// DC-blocking 1st-order HPF at ~10 Hz, fs = 44100 Hz
// ---------------------------------------------------------------------------
static const double HPF_COEFFS[3] = {
    9.992881277161200e-01,  // b0
   -9.992881277161200e-01,  // b1
   -9.985762554322400e-01,  // a1
};

// ---------------------------------------------------------------------------
// Receiver
// ---------------------------------------------------------------------------
Receiver::Receiver(double sample_rate, double frequency)
    : sample_rate_(sample_rate), frequency_(frequency) {
    // DC-blocking HPF
    filters_.emplace_back(HPF_COEFFS[0], HPF_COEFFS[1], 0.0, HPF_COEFFS[2], 0.0);
    // 4 LPF biquad sections
    for (int i = 0; i < 4; ++i) {
        filters_.emplace_back(LPF_COEFFS[i][0], LPF_COEFFS[i][1],
                              LPF_COEFFS[i][2], LPF_COEFFS[i][3],
                              LPF_COEFFS[i][4]);
    }
}

Eigen::VectorXf Receiver::demodulate(const Eigen::VectorXf& air_buffer, double start_time) {
    size_t n = air_buffer.size();
    Eigen::VectorXf out(n);

    for (size_t i = 0; i < n; ++i) {
        double t = start_time + static_cast<double>(i) / sample_rate_;
        double carrier = std::cos(2.0 * M_PI * frequency_ * t);

        // 1. Multiply by carrier (product detector)
        float s = static_cast<float>(air_buffer[i] * carrier);

        // 2. Run through the filter chain
        for (auto& f : filters_) {
            s = f.process(s);
        }

        out[i] = s;
    }

    return out;
}
