#include "spectrum.h"

#include <esp_dsp.h>

#include <cmath>

namespace spectrum {
namespace {

constexpr size_t N = audio::kBlockSize;
float s_window[N];
__attribute__((aligned(16))) float s_fft[2 * N];  // interleaved re, im

}  // namespace

bool begin() {
  dsps_wind_hann_f32(s_window, N);
  return dsps_fft2r_init_fc32(nullptr, N) == ESP_OK;
}

void compute(const float* samples, float* db, size_t count) {
  for (size_t i = 0; i < N; i++) {
    s_fft[2 * i] = samples[i] * s_window[i];
    s_fft[2 * i + 1] = 0;
  }
  dsps_fft2r_fc32(s_fft, N);
  dsps_bit_rev_fc32(s_fft, N);

  // A full-scale sine peaks at N/4: half its energy is in the mirrored bin, and the
  // Hann window halves the amplitude.
  constexpr float kScale = 4.0f / N;
  for (size_t i = 0; i < count; i++) {
    const float re = s_fft[2 * (i + 1)] * kScale;
    const float im = s_fft[2 * (i + 1) + 1] * kScale;
    db[i] = 10.0f * log10f(re * re + im * im + 1e-12f);
  }
}

}  // namespace spectrum
