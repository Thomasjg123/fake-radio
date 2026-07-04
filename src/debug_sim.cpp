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

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

int main() {
    try {
        AudioData audio1 = load_wav("data/station1.wav");
        AudioData audio2 = load_wav("data/station2.wav");

        int sample_rate = audio1.sample_rate;
        size_t chunk_size = 4096;
        VirtualAir air(sample_rate, chunk_size);

        double carrier1 = 5000.0;
        double carrier2 = 15000.0;
        Station station1(sample_rate, carrier1);
        Station station2(sample_rate, carrier2);

        Receiver receiver1(sample_rate, carrier1);
        Receiver receiver2(sample_rate, carrier2);

        std::cout << "Receiver1 freq: " << receiver1.get_carrier_frequency() << std::endl;
        std::cout << "Receiver2 freq: " << receiver2.get_carrier_frequency() << std::endl;

        double audio_gain = 1.0;
        double current_time = 0.0;

        int num_chunks = std::min(
            static_cast<int>(audio1.samples.size() / chunk_size),
            static_cast<int>(audio2.samples.size() / chunk_size)
        );
        num_chunks = std::min(num_chunks, 5);

        for (int c = 0; c < num_chunks; ++c) {
            size_t offset = c * chunk_size;
            Eigen::VectorXf input1 = audio1.samples.segment(offset, chunk_size) * audio_gain;
            Eigen::VectorXf input2 = audio2.samples.segment(offset, chunk_size) * audio_gain;

            input1 = input1.array().max(-0.99f).min(0.99f);
            input2 = input2.array().max(-0.99f).min(0.99f);

            Eigen::VectorXf mod1 = station1.generate_modulated_chunk(input1, current_time);
            Eigen::VectorXf mod2 = station2.generate_modulated_chunk(input2, current_time);

            air.fill_buffer(mod1);
            air.add_to_buffer(mod2);

            Eigen::VectorXf rec1 = receiver1.demodulate(air.get_buffer(), current_time);
            Eigen::VectorXf rec2 = receiver2.demodulate(air.get_buffer(), current_time);

            std::cout << "--- Chunk " << c << " (time=" << current_time << ") ---" << std::endl;
            std::cout << "  input1[0]=" << input1[0] << " input2[0]=" << input2[0] << std::endl;
            // Print first 5 samples from each receiver
            for (int i = 0; i < 5; ++i) {
                std::cout << "  [" << i << "] rec1=" << rec1[i] << " rec2=" << rec2[i] << std::endl;
            }
            // Print sample at position 100 to check steady state
            std::cout << "  [100] rec1=" << rec1[100] << " rec2=" << rec2[100] << std::endl;

            // Compute similarity between rec1 and rec2
            double diff = (rec1 - rec2).squaredNorm() / chunk_size;
            double rec1_pwr = rec1.squaredNorm() / chunk_size;
            double rec2_pwr = rec2.squaredNorm() / chunk_size;
            std::cout << "  |rec1-rec2|^2/chunk=" << diff << " rec1_pwr=" << rec1_pwr << " rec2_pwr=" << rec2_pwr << std::endl;

            current_time += static_cast<double>(chunk_size) / sample_rate;
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
