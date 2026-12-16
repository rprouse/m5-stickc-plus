// Audio Meter for the M5StickC Plus.
//
//   Title --A--> Spectrogram <--B--> Level
//     ^--------------A------------------'
#include <M5Unified.h>

#include "audio_input.h"
#include "screens.h"
#include "spectrum.h"

namespace {

enum class Screen { Title, Spectrogram, Level };
Screen s_screen = Screen::Title;
float s_samples[audio::kBlockSize];

void show(Screen next) {
  s_screen = next;
  switch (next) {
    case Screen::Title:       screens::showTitle(); break;
    case Screen::Spectrogram: screens::enterSpectrogram(); break;
    case Screen::Level:       screens::enterLevel(); break;
  }
}

[[noreturn]] void fail(const char* message) {
  Serial.println(message);
  screens::showError(message);
  for (;;) delay(1000);
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  M5.begin(cfg);
  M5.Display.setRotation(3);  // landscape, same way up as the factory firmware
  M5.Display.setBrightness(128);
  Serial.printf("Audio Meter: board id %d, display %dx%d\n", static_cast<int>(M5.getBoard()),
                static_cast<int>(M5.Display.width()), static_cast<int>(M5.Display.height()));

  if (!screens::begin()) fail("Out of memory");
  if (!spectrum::begin()) fail("FFT init failed");
  if (!audio::begin()) fail("Microphone init failed");

  show(Screen::Title);
}

void loop() {
  M5.update();

  if (M5.BtnA.wasPressed()) {
    show(s_screen == Screen::Title ? Screen::Spectrogram : Screen::Title);
  } else if (M5.BtnB.wasPressed() && s_screen != Screen::Title) {
    show(s_screen == Screen::Spectrogram ? Screen::Level : Screen::Spectrogram);
  }

  // Always drain the microphone, so a meter never starts on stale audio
  if (!audio::read(s_samples)) {
    delay(1);
    return;
  }
  if (s_screen == Screen::Spectrogram) screens::updateSpectrogram(s_samples);
  if (s_screen == Screen::Level) screens::updateLevel(s_samples);
}
