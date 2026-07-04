# Fake Radio

An AM radio simulation that builds a complete virtual RF environment — two stations broadcasting into shared spectrum, with a tunable receiver that can hear the stations, the crosstalk, and the whistles when you're not quite on frequency.

## Project Structure

```
├── CMakeLists.txt          – C++ build configuration
├── serve.py                – HTTP server for the web tuner
├── plan.md                 – Original project vision & phases
│
├── src/                    – C++ simulation engine
│   ├── main.cpp            – Multi-station test runner
│   ├── debug_sim.cpp       – Debug version with verbose output
│   ├── virtual_air.cpp/hpp – Shared spectrum buffer ("the air")
│   ├── station.cpp/hpp     – AM transmitter
│   ├── receiver.cpp/hpp    – Tunable receiver with 8th-order Butterworth LPF
│   └── audio_utils.cpp/hpp – WAV file loading
│
├── radio-web/              – Web-based continuous tuner (Phase 5)
│   ├── index.html          – Radio UI faceplate
│   ├── style.css           – Dark theme styling
│   ├── app.js              – AudioWorklet setup, WAV loading, UI logic
│   └── tuner-processor.js  – Real-time AM modulation/demodulation engine
│
├── data/
│   ├── station1.wav        – Audio source for station 1
│   └── station2.wav        – Audio source for station 2
│
├── external/
│   ├── dr_wav.h            – Single-header WAV loader
│   ├── eigen/              – Eigen linear algebra library
│   └── kissfft/            – KISS FFT library
│
├── build/                  – CMake build artifacts (generated)
├── outputfiles/            – Recovered WAV files (generated)
└── .gitignore
```

## Build the C++ Simulator

**Dependencies:** CMake, a C++17 compiler, ncurses (dev), Eigen (bundled in `external/`).

```bash
# Configure
cmake -S . -B build

# Build
cmake --build build

# Run the multi-station test
./build/radio_sim
```

This loads `data/station1.wav` and `data/station2.wav`, modulates them at 5 kHz and 15 kHz carriers, mixes them into a shared virtual air buffer, then demodulates each back. Results (MSE, correlation, recovered WAVs) go to `outputfiles/`.

## Run the Web Tuner

No dependencies — just Python 3.

```bash
python3 serve.py
```

Then open http://localhost:8000/radio-web/ in a browser.

- Press **PLAY** to start both stations on loop
- Drag the tuning dial to sweep 0–20 kHz
- Click **Station 1 (5 kHz)** or **Station 2 (15 kHz)** to snap to a station
- Hear the stations, partial overlap, and whistles — exactly like an old analog AM radio

## How It Works

```
Station 1 (5 kHz) ──→ (1 + audio) × cos(ω₁t) ──┐
                                                  ├──→ Virtual Air ──→ Receiver ──→ Audio
Station 2 (15 kHz) ──→ (1 + audio) × cos(ω₂t) ──┘
```

The receiver multiplies the summed air signal by `cos(ω_tune * t)`, passes it through a DC-blocking high-pass filter, then an 8th-order Butterworth low-pass filter (4.5 kHz cutoff), and outputs the recovered audio. When the tuning frequency doesn't match a station exactly, you hear the characteristic interference patterns of AM radio.

## License

MIT
