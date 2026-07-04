#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "audio_utils.hpp"
#include <iostream>
#include <stdexcept>

AudioData load_wav(const std::string& filename) {
    unsigned int channels;
    unsigned int sampleRate;
    drwav_uint64 totalPCMFrameCount;
    
    std::cout << "Attempting to load: " << filename << std::endl;
    
    float* pSampleData = drwav_open_file_and_read_pcm_frames_f32(filename.c_str(), &channels, &sampleRate, &totalPCMFrameCount, nullptr);

    if (pSampleData == nullptr) {
        throw std::runtime_error("Failed to load wav file: " + filename);
    }

    if (channels > 1) {
        std::cout << "Warning: Stereo/Multi-channel WAV detected. Mixing to mono." << std::endl;
    }

    Eigen::VectorXf mono_samples(totalPCMFrameCount);

    for (size_t i = 0; i < totalPCMFrameCount; ++i) {
        float sum = 0.0f;
        for (unsigned int c = 0; c < channels; ++c) {
            sum += pSampleData[i * channels + c];
        }
        mono_samples[i] = sum / static_cast<float>(channels);
    }

    drwav_free(pSampleData, nullptr);

    return {mono_samples, static_cast<int>(sampleRate)};
}
