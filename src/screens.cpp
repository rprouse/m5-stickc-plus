#include "screens.h"

#include <algorithm>
#include <cmath>

#include "audio_input.h"
#include "spectrum.h"

namespace screens {
namespace {

constexpr int kWidth = 240;
constexpr int kHeight = 135;
constexpr int kHeaderHeight = 15;
constexpr int kBodyHeight = kHeight - kHeaderHeight;  // 120, one FFT bin per row

// Spectrogram colour range, in dBFS per FFT bin
constexpr float kSpecMinDb = -90;
constexpr float kSpecMaxDb = -30;

// Level bar
constexpr float kLevelMinDb = -70;
constexpr float kLevelMaxDb = 0;
constexpr float kReleaseDbPerBlock = 0.8f;  // fall rate, ~35 dB/s
constexpr float kPeakFallDbPerBlock = 0.5f;
constexpr uint32_t kPeakHoldMs = 1000;
constexpr int kBarX = 10, kBarY = 72, kBarW = 220, kBarH = 24;

M5Canvas s_body(&M5.Display);
uint16_t s_palette[256];
int s_column = 0;

float s_level = kLevelMinDb;
float s_peak = kLevelMinDb;
uint32_t s_peakAt = 0;

// Black -> blue -> magenta -> red -> yellow -> white
void buildPalette() {
  static constexpr uint8_t stops[][3] = {{0, 0, 0},   {0, 0, 160},   {160, 0, 160},
                                         {255, 0, 0}, {255, 255, 0}, {255, 255, 255}};
  constexpr int segments = std::size(stops) - 1;
  for (int i = 0; i < 256; i++) {
    const float pos = i / 255.0f * segments;
    const int s = std::min(static_cast<int>(pos), segments - 1);
    const float f = pos - s;
    uint8_t c[3];
    for (int k = 0; k < 3; k++) c[k] = stops[s][k] + (stops[s + 1][k] - stops[s][k]) * f;
    s_palette[i] = M5.Display.color565(c[0], c[1], c[2]);
  }
}

void drawHeader(const char* left, const char* right) {
  auto& d = M5.Display;
  d.fillRect(0, 0, kWidth, kHeaderHeight, TFT_NAVY);
  d.setFont(&fonts::Font0);
  d.setTextSize(1);
  d.setTextColor(TFT_WHITE, TFT_NAVY);
  d.setTextDatum(middle_left);
  d.drawString(left, 4, kHeaderHeight / 2);
  d.setTextDatum(middle_right);
  d.drawString(right, kWidth - 4, kHeaderHeight / 2);
}

int barX(float db) {
  const float f = (db - kLevelMinDb) / (kLevelMaxDb - kLevelMinDb);
  return std::clamp(static_cast<int>(f * kBarW), 0, kBarW);
}

}  // namespace

bool begin() {
  buildPalette();
  s_body.setColorDepth(16);
  return s_body.createSprite(kWidth, kBodyHeight) != nullptr;
}

void showTitle() {
  auto& d = M5.Display;
  d.startWrite();
  d.fillScreen(TFT_BLACK);
  d.setTextDatum(middle_center);
  d.setTextSize(1);
  d.setTextColor(TFT_CYAN, TFT_BLACK);
  d.setFont(&fonts::FreeSansBold18pt7b);
  d.drawString("Audio Meter", kWidth / 2, 50);
  d.setTextColor(TFT_WHITE, TFT_BLACK);
  d.setFont(&fonts::Font2);
  d.drawString("Press A to start", kWidth / 2, 100);
  d.endWrite();
}

void showError(const char* message) {
  auto& d = M5.Display;
  d.fillScreen(TFT_RED);
  d.setTextDatum(middle_center);
  d.setFont(&fonts::Font2);
  d.setTextSize(1);
  d.setTextColor(TFT_WHITE, TFT_RED);
  d.drawString(message, kWidth / 2, kHeight / 2);
}

void enterSpectrogram() {
  char range[24];
  snprintf(range, sizeof(range), "0-%.1f kHz", kBodyHeight * spectrum::kBinHz / 1000);
  drawHeader("SPECTROGRAM", range);
  s_body.fillScreen(TFT_BLACK);
  s_body.pushSprite(0, kHeaderHeight);
  s_column = 0;
}

void updateSpectrogram(const float* samples) {
  float db[kBodyHeight];
  spectrum::compute(samples, db, kBodyHeight);

  for (int i = 0; i < kBodyHeight; i++) {
    const float f = (db[i] - kSpecMinDb) / (kSpecMaxDb - kSpecMinDb);
    s_body.drawPixel(s_column, kBodyHeight - 1 - i,
                     s_palette[static_cast<int>(std::clamp(f, 0.0f, 1.0f) * 255)]);
  }
  s_column = (s_column + 1) % kWidth;

  // The canvas is a ring of columns and s_column is now the oldest. Draw it in two
  // parts so the oldest lands on the left edge and the newest on the right.
  M5.Display.startWrite();
  s_body.pushSprite(-s_column, kHeaderHeight);
  if (s_column > 0) s_body.pushSprite(kWidth - s_column, kHeaderHeight);
  M5.Display.endWrite();
}

void enterLevel() {
  drawHeader("LEVEL", "uncalibrated");
  s_level = s_peak = kLevelMinDb;
  s_peakAt = millis();
}

void updateLevel(const float* samples) {
  // Jump up straight away, fall back slowly so the reading is easy to follow
  const float db = audio::levelDb(samples);
  s_level = std::max({db, s_level - kReleaseDbPerBlock, kLevelMinDb});

  const uint32_t now = millis();
  if (s_level >= s_peak) {
    s_peak = s_level;
    s_peakAt = now;
  } else if (now - s_peakAt > kPeakHoldMs) {
    s_peak = std::max(s_peak - kPeakFallDbPerBlock, s_level);
  }

  auto& c = s_body;
  c.fillScreen(TFT_BLACK);

  char text[16];
  snprintf(text, sizeof(text), "%d", static_cast<int>(lroundf(s_level)));
  c.setTextColor(TFT_WHITE);
  c.setFont(&fonts::FreeSansBold24pt7b);
  c.setTextDatum(middle_right);
  c.drawString(text, 125, 34);
  c.setFont(&fonts::Font2);
  c.setTextDatum(middle_left);
  c.drawString("dBFS", 135, 42);
  snprintf(text, sizeof(text), "peak %d", static_cast<int>(lroundf(s_peak)));
  c.setTextColor(TFT_LIGHTGREY);
  c.drawString(text, 180, 42);

  // Bar: green, yellow above -20 dBFS, red above -6 dBFS
  struct Zone {
    float from, to;
    uint16_t colour;
  };
  static constexpr Zone zones[] = {
      {kLevelMinDb, -20, TFT_GREEN}, {-20, -6, TFT_YELLOW}, {-6, kLevelMaxDb, TFT_RED}};
  const int level = barX(s_level);
  for (const auto& z : zones) {
    const int from = barX(z.from);
    const int to = std::min(barX(z.to), level);
    if (to > from) c.fillRect(kBarX + from, kBarY, to - from, kBarH, z.colour);
  }
  c.fillRect(kBarX + std::min(barX(s_peak), kBarW - 2), kBarY, 2, kBarH, TFT_WHITE);
  c.drawRect(kBarX - 2, kBarY - 2, kBarW + 4, kBarH + 4, TFT_DARKGREY);

  c.setFont(&fonts::Font0);
  c.setTextDatum(top_center);
  for (int tick = -60; tick <= -10; tick += 10) {
    c.drawNumber(tick, kBarX + barX(tick), kBarY + kBarH + 6);
  }

  c.pushSprite(0, kHeaderHeight);
}

}  // namespace screens
