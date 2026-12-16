#pragma once
// The three screens. Landscape, 240x135.
#include <M5Unified.h>

namespace screens {

// Allocates the off-screen buffer shared by the meter screens.
bool begin();

void showTitle();
void showError(const char* message);

// Scrolling spectrogram (frequency up, time left to right, level as colour).
void enterSpectrogram();
void updateSpectrogram(const float* samples);

// Level bar with peak hold.
void enterLevel();
void updateLevel(const float* samples);

}  // namespace screens
