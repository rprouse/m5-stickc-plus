#include "audio_input.h"

#include <M5Unified.h>

#include <cmath>

namespace audio {
namespace {

// M5.Mic has two request slots. Keeping both filled makes the recording gapless.
int16_t s_blocks[2][kBlockSize];
uint8_t s_oldest = 0;

bool queue(uint8_t i) { return M5.Mic.record(s_blocks[i], kBlockSize, kSampleRate); }

}  // namespace

bool begin() {
  auto cfg = M5.Mic.config();
  cfg.sample_rate = kSampleRate;
  // The PDM clock is 64 x sample_rate x over_sampling. The default of 2 would clock the
  // microphone at 5.6 MHz, so use 1 (2.8 MHz, the same as the factory firmware).
  cfg.over_sampling = 1;
  M5.Mic.config(cfg);

  return M5.Mic.begin() && queue(0) && queue(1);
}

bool read(float* samples) {
  if (M5.Mic.isRecording() >= 2) return false;

  const int16_t* block = s_blocks[s_oldest];
  float mean = 0;
  for (size_t i = 0; i < kBlockSize; i++) mean += block[i];
  mean /= kBlockSize;
  for (size_t i = 0; i < kBlockSize; i++) samples[i] = (block[i] - mean) / 32768.0f;

  queue(s_oldest);
  s_oldest ^= 1;
  return true;
}

float levelDb(const float* samples) {
  float sum = 0;
  for (size_t i = 0; i < kBlockSize; i++) sum += samples[i] * samples[i];
  return 10.0f * log10f(sum / kBlockSize + 1e-12f);
}

}  // namespace audio
