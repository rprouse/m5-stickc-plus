# AGENTS.md - M5StickC Plus Audio Meter

Guidance for AI agents (and humans) working on this repo.

## Project goal

A sample project for the M5StickC Plus that is easy to extend. It boots to an "Audio Meter" title
screen. Button A opens a scrolling spectrogram, button B switches between that and a level meter,
and button A returns to the title.

## Hardware: M5StickC Plus

> Not the M5StickC (80x160 display) and not the M5StickC Plus**2** (ESP32-PICO-V3-02, 8 MB flash,
> PSRAM, no AXP192). Their pins and power handling differ.

| Item | Detail |
|---|---|
| SoC | ESP32-PICO-D4, dual-core LX6 @ 240 MHz, 520 KB SRAM, **no PSRAM** |
| Flash | 4 MB |
| Display | 1.14" 135x240 ST7789v2, SPI |
| Microphone | SPM1423, PDM |
| PMU | AXP192 (I2C 0x34): battery, charging, display power and backlight |
| IMU | MPU6886 (I2C 0x68) |
| RTC | BM8563 (I2C 0x51) |
| Other | 2 buttons + power button, red LED, IR transmitter, passive buzzer |
| Battery | 120 mAh |
| USB | USB-C through an FTDI USB-UART (VID 0403, PID 6001), not native USB |
| Wireless | 2.4 GHz Wi-Fi, Bluetooth |

### GPIO map

| Function | GPIO |
|---|---|
| Button A (front) / Button B (side) | 37 / 39 (active low, input only) |
| Power button | AXP192, no GPIO. Use `M5.BtnPWR` |
| LCD MOSI / CLK / DC / RST / CS | 15 / 13 / 23 / 18 / 5 |
| LCD backlight | AXP192, no GPIO. Use `M5.Display.setBrightness()` |
| Mic CLK / DATA | 0 / 34 |
| Internal I2C SDA / SCL (AXP192, MPU6886, BM8563) | 21 / 22 (`M5.In_I2C`) |
| AXP192/RTC interrupt | 35 |
| Red LED | 10 (active low) |
| IR transmitter | 9 |
| Buzzer | 2 |
| Grove port (HY2.0-4P): SDA / SCL | 32 / 33 (`M5.Ex_I2C`, `Wire` defaults) |
| HAT header | 0, 25/26, 36 |
| UART0 TX / RX (USB serial) | 1 / 3 |

Free for add-ons: 32, 33 (Grove), 26, and 25 **or** 36.

### Gotchas

- **G25 and G36 share one HAT pin.** When using one, leave the other floating, for example
  `gpio_pulldown_dis(GPIO_NUM_25); gpio_pullup_dis(GPIO_NUM_25);` before reading G36.
- **G0 is the mic clock** and is also on the HAT header. A HAT that uses G0 conflicts with the mic.
- **G34-39 are input only** and have no internal pull-ups.
- **AXP192 rails**: LDO2 = backlight, LDO3 = LCD, LDOio0 = microphone, DC-DC1 = ESP32 and MPU6886
  3.3 V, LDO1 = RTC. Writing AXP192 registers directly can turn off the screen or the ESP32.
  Use `M5.Power` and `M5.Display`.
- 5 V input must be 4.8-5.5 V.
- Power button: M5Stack's docs say single click to power on or reset, double click to power off.
  Their factory library instead configures a 4 second hold for power off.

## Toolchain / build

- PlatformIO using the **pioarduino** fork (VS Code extension `pioarduino.pioarduino-ide`).
- Platform pinned to `55.03.313` = Arduino core **3.3.13** / ESP-IDF **5.5.6**.
- On the original dev machine the PlatformIO core is in `D:\packages\platformio`, and `pio` is not on PATH.
- **Run pio from PowerShell or cmd, not Git Bash.** pioarduino's tool installer refuses to run under MSYS.

```powershell
$env:PLATFORMIO_CORE_DIR='D:\packages\platformio'
$pio='D:\packages\platformio\penv\Scripts\pio.exe'
& $pio run                    # build
& $pio run -t upload          # flash COM7
& $pio device monitor         # serial @115200 (opening the port may reset the board)
```

- **Board file**: `boards/m5stick-c-plus.json` is local to this project. The platform only ships
  `m5stick-c.json`, which names a variant that Arduino core 3.3.13 no longer has
  (`pins_arduino.h: No such file`). The local file uses the core's `m5stack_stickc_plus` variant.
- **Upload speed**: supported rates are 115200, 250000, 500000, 750000 and 1500000. 921600, common
  in other ESP32 projects, is not on M5Stack's list.
- **Partitions**: the default 4 MB table is in use. See [Storage](#storage) for the options.

### Libraries (pinned in platformio.ini)

| Library | Version | Why |
|---|---|---|
| M5Unified | 0.3.1 | Display, mic, buttons, power, IMU, RTC, buzzer. Detects the board at runtime |
| M5GFX | 0.3.1 | Graphics. Dependency of M5Unified |
| esp-dsp | bundled with the Arduino core | FFT. No `lib_deps` entry needed |

**Don't add the old `M5StickCPlus` library.** It uses Arduino core 2.x calls (`ledcSetup`,
`ledcAttachPin`) that core 3.x removed. Most of M5Stack's examples for this board target it, so
port them:

| M5StickCPlus | M5Unified |
|---|---|
| `#include <M5StickCPlus.h>` | `#include <M5Unified.h>` |
| `M5.Lcd` | `M5.Display` |
| `TFT_eSprite s(&M5.Lcd)` | `M5Canvas s(&M5.Display)` |
| `M5.Axp.ScreenBreath(80)` | `M5.Display.setBrightness(0-255)` |
| `M5.Axp.GetBatVoltage()` (volts) | `M5.Power.getBatteryVoltage()` (millivolts) |
| `M5.Beep.tone(4000)` | `M5.Speaker.tone(4000, ms)` |
| Raw `i2s_read()` | `M5.Mic.record()` |

## Storage

The 4 MB flash is shared between the app and files. There is no SD card slot. The project doesn't
store any files yet. Choose the split with `board_build.partitions` in `platformio.ini`:

| Partition table | File storage | Max app size | OTA updates |
|---|---|---|---|
| `default.csv` (current) | 1.375 MB | 1.25 MB | Yes |
| `min_spiffs.csv` | 128 KB | 1.875 MB | Yes |
| `huge_app.csv` | 896 KB | 3 MB | No |
| `no_ota.csv` | 1.875 MB | 2 MB | No |
| `noota_3g.csv` | 2.875 MB | 1 MB | No |

The app is about 0.57 MB. Wi-Fi or Bluetooth can push it past 1 MB, so prefer `no_ota.csv` over
`noota_3g.csv` when more file space is needed.

- **Files**: use LittleFS (bundled with the core). Set `board_build.filesystem = littlefs`, then
  `#include <LittleFS.h>` and call `LittleFS.begin(true)` (`true` formats on first use). Usable space is slightly
  less than the table shows.
- **Preloading files**: put them in `data/` and run `pio run -t uploadfs`. This **replaces
  everything** in file storage.
- **Settings**: use `Preferences` (NVS) for small values. It has its own 20 KB partition.
- **Changing the partition table** usually wipes stored files.
- **Flash wear**: batch frequent writes such as logs.
- **Audio**: 16-bit mono at 44.1 kHz is about 88 KB/s, so the default space holds about 16 seconds
  (about 45 seconds at 16 kHz). Flash writes can stall the loop, so write from a separate task.

## Code layout

```
platformio.ini              Build configuration, all versions pinned
boards/m5stick-c-plus.json  Board definition
src/
  main.cpp                  setup(), loop(), button handling, screen switching
  audio_input.*             Gapless mic capture in 1024-sample blocks, RMS level
  spectrum.*                Hann window + FFT of one block -> dBFS per bin
  screens.*                 Drawing for the title, spectrogram and level screens
```

To add a screen: add it to the `Screen` enum in `main.cpp`, add `enter`/`update` functions to
`screens.*`, then handle it in `show()` and `loop()`.

### How the audio works

- 44.1 kHz mono, 1024 samples per block = 23 ms, ~43 blocks per second. FFT bins are 43 Hz wide, and
  the spectrogram shows bins 1-120 (one per pixel row), up to 5.2 kHz.
- `over_sampling` **must stay at 1** at this sample rate. The PDM clock is 64 x rate x over_sampling,
  and M5Unified's default of 2 would clock the mic at 5.6 MHz.
- Two buffers are always queued with `M5.Mic`. `loop()` must get back to `audio::read()` within about
  23 ms or samples are dropped. Processing and drawing take 13-16 ms, so there is little room for
  more work in the loop. Put slow work (Wi-Fi, HTTP) in its own FreeRTOS task.
- The screen buffer is a 240x120 16-bit canvas (58 KB of heap). About 207 KB is free at runtime.
- Levels are dBFS, not dB SPL. The quiet-room floor measured about -57 dBFS on the original board.
  Colour and bar ranges are constants at the top of `screens.cpp`.

## Checking changes

There are no automated tests. Build, flash, and check the serial log for
`[Autodetect] M5StickCPlus` and `Audio Meter: board id 4, display 240x135`.

The display can be read back, which helps when you can't see the board: temporarily add code that
sends `M5.Display.readRectRGB()` rows over serial, and rebuild the image on the PC.

## References

- Board docs: https://docs.m5stack.com/en/core/StickC-Plus
- Factory firmware (`DisplayMicro`, `MicRecordfft`): https://github.com/m5stack/M5StickC-Plus/tree/master/examples/FactoryTest
- M5Unified: https://github.com/m5stack/M5Unified
- M5GFX: https://github.com/m5stack/M5GFX
