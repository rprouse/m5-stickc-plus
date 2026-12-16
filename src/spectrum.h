#pragma once
// FFT of one audio block, using the esp-dsp library bundled with the Arduino core.
#include <cstddef>

#include "audio_input.h"

namespace spectrum {

constexpr float kBinHz = static_cast<float>(audio::kSampleRate) / audio::kBlockSize;  // ~43 Hz

bool begin();

// Writes the level in dBFS of bins 1..count to `db` (bin 0, DC, is skipped).
// count must be less than audio::kBlockSize / 2.
void compute(const float* samples, float* db, size_t count);

}  // namespace spectrum
