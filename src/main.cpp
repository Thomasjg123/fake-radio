#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <complex>
#include <fstream>
#include <Eigen/Dense>
#include "virtual_air.hpp"
#include "station.hpp"
#include "receiver.hpp"
#include "audio_utils.hpp"
#include "dr_wav.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main() {
    try {
        std::cout << "Loading WAV files..." << std::endl;
        AudioData audio1 = load_wav("data/station1.wav");
        AudioData audio2 = load_wav("data/station2.wav");

        int sample_rate = audio1.sample_rate;
        size_t chunk_size = 4096;
        VirtualAir air(sample_rate, chunk_size);

        // Carriers are 10 kHz apart for clean LPF separation
        double carrier1 = 5000.0;
        double carrier2 = 15000.0;
        Station station1(sample_rate, carrier1);
        Station station2(sample_rate, carrier2);

        Receiver receiver1(sample_rate, carrier1);
        Receiver receiver2(sample_rate, carrier2);

        // Normalize audio to use full modulation depth
        float max_amp1 = audio1.samples.array().abs().maxCoeff();
        float max_amp2 = audio2.samples.array().abs().maxCoeff();
        float global_max = std::max(max_amp1, max_amp2);
        // Target 90% modulation depth
        float gain = (global_max > 0.001f) ? 0.9f / global_max : 1.0f;

        std::cout << "Starting Multi-Station Test (Phase 4)..." << std::endl;
        std::cout << "  Station 1 carrier: " << carrier1 << " Hz" << std::endl;
        std::cout << "  Station 2 carrier: " << carrier2 << " Hz" << std::endl;
        std::cout << "  Max amp s1: " << max_amp1 << ", s2: " << max_amp2 << ", gain: " << gain << std::endl;

        std::vector<float> all_rec1, all_rec2;
        all_rec1.reserve(audio1.samples.size());
        all_rec2.reserve(audio2.samples.size());

        std::ofstream csv_file("outputfiles/results.csv");
        csv_file << "chunk,mse1,mse2,corr1,corr2,crosscorr1,crosscorr2" << std::endl;

        double current_time = 0.0;
        int num_chunks = std::min(
            static_cast<int>(audio1.samples.size() / chunk_size),
            static_cast<int>(audio2.samples.size() / chunk_size)
        );

        for (int c = 0; c < num_chunks; ++c) {
            size_t offset = c * chunk_size;

            Eigen::VectorXf input1 = audio1.samples.segment(offset, chunk_size) * gain;
            Eigen::VectorXf input2 = audio2.samples.segment(offset, chunk_size) * gain;

            Eigen::VectorXf mod1 = station1.generate_modulated_chunk(input1, current_time);
            Eigen::VectorXf mod2 = station2.generate_modulated_chunk(input2, current_time);

            air.fill_buffer(mod1);
            air.add_to_buffer(mod2);

            Eigen::VectorXf rec1 = receiver1.demodulate(air.get_buffer(), current_time);
            Eigen::VectorXf rec2 = receiver2.demodulate(air.get_buffer(), current_time);

            // Expected: output = 2 * rec = input
            // (rec is audio/2 after DC removal)
            Eigen::VectorXf out1 = 2.0f * rec1;
            Eigen::VectorXf out2 = 2.0f * rec2;

            double mse1 = (out1 - input1).squaredNorm() / chunk_size;
            double mse2 = (out2 - input2).squaredNorm() / chunk_size;

            // Normalized cross-correlation: out·in / (|out|*|in|)
            double dot_ii1 = input1.dot(input1);
            double dot_oo1 = out1.dot(out1);
            double dot_io1 = input1.dot(out1);
            double corr1 = (dot_ii1 > 0 && dot_oo1 > 0) ? dot_io1 / std::sqrt(dot_ii1 * dot_oo1) : 0.0;

            double dot_ii2 = input2.dot(input2);
            double dot_oo2 = out2.dot(out2);
            double dot_io2 = input2.dot(out2);
            double corr2 = (dot_ii2 > 0 && dot_oo2 > 0) ? dot_io2 / std::sqrt(dot_ii2 * dot_oo2) : 0.0;

            // Cross-correlation with other station (should be low)
            double dot_cross1 = input2.dot(out1);
            double cross_corr1 = (dot_ii2 > 0 && dot_oo1 > 0) ? dot_cross1 / std::sqrt(dot_ii2 * dot_oo1) : 0.0;

            double dot_cross2 = input1.dot(out2);
            double cross_corr2 = (dot_ii1 > 0 && dot_oo2 > 0) ? dot_cross2 / std::sqrt(dot_ii1 * dot_oo2) : 0.0;

            csv_file << c << "," << mse1 << "," << mse2 << ","
                     << corr1 << "," << corr2 << ","
                     << cross_corr1 << "," << cross_corr2 << std::endl;

            if (c % 3 == 0) {
                std::cout << "Chunk " << c << ":"
                          << " MSE1=" << mse1 << " corr1=" << corr1
                          << " MSE2=" << mse2 << " corr2=" << corr2
                          << " (cross: " << cross_corr1 << "/" << cross_corr2 << ")"
                          << std::endl;
            }

            all_rec1.insert(all_rec1.end(), out1.data(), out1.data() + out1.size());
            all_rec2.insert(all_rec2.end(), out2.data(), out2.data() + out2.size());

            current_time += static_cast<double>(chunk_size) / sample_rate;
        }

        csv_file.close();

        // Write WAV files
        drwav_data_format fmt;
        fmt.container = drwav_container_riff;
        fmt.format = DR_WAVE_FORMAT_PCM;
        fmt.channels = 1;
        fmt.sampleRate = static_cast<drwav_uint32>(sample_rate);
        fmt.bitsPerSample = 16;

        auto write_wav = [&](const char* path, const std::vector<float>& samples) {
            drwav wav;
            if (!drwav_init_file_write(&wav, path, &fmt, nullptr)) return;
            float peak = 0.0f;
            for (float s : samples) peak = std::max(peak, std::abs(s));
            float norm = (peak > 0.001f) ? 32767.0f / peak : 1.0f;
            std::vector<drwav_int16> buf(samples.size());
            for (size_t i = 0; i < samples.size(); ++i)
                buf[i] = static_cast<drwav_int16>(samples[i] * norm);
            drwav_write_pcm_frames(&wav, samples.size(), buf.data());
            drwav_uninit(&wav);
            std::cout << "  Wrote " << path << " (peak=" << peak << ")" << std::endl;
        };

        write_wav("outputfiles/recovered1.wav", all_rec1);
        write_wav("outputfiles/recovered2.wav", all_rec2);

        std::cout << "Done. Check results.csv and recovered*.wav" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
