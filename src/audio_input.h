#pragma once
// Continuous capture from the built-in SPM1423 PDM microphone.
#include <cstddef>
#include <cstdint>

namespace audio {

constexpr uint32_t kSampleRate = 44100;
constexpr size_t kBlockSize = 1024;  // samples per block, ~23 ms. Must be a power of two (FFT size).

// Starts the microphone. Call after M5.begin().
bool begin();

// Copies the next finished block into `samples` (kBlockSize values, DC removed, range -1..1).
// Returns false immediately if no block is ready. Recording continues in the background.
bool read(float* samples);

// RMS level of a block in dBFS (0 = full scale, silence is negative).
float levelDb(const float* samples);

}  // namespace audio
