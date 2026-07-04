#ifndef AUDIO_UTILS_HPP
#define AUDIO_UTILS_HPP

#include <vector>
#include <string>
#include <Eigen/Dense>

struct AudioData {
    Eigen::VectorXf samples;
    int sample_rate;
};

AudioData load_wav(const std::string& filename);

#endif // AUDIO_UTILS_HPP
