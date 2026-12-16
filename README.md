# Audio Meter for the M5StickC Plus

A small PlatformIO sample project for the [M5StickC Plus](https://docs.m5stack.com/en/core/StickC-Plus).
It's a cut-down version of the microphone screen in M5Stack's
[factory firmware](https://github.com/m5stack/M5StickC-Plus/tree/master/examples/FactoryTest),
ported to the current [M5Unified](https://github.com/m5stack/M5Unified) library, with a level meter added.

## Using it

The board boots to a title screen.

| Screen | Button A (front, "M5") | Button B (side) |
|---|---|---|
| Title | Start the spectrogram | - |
| Spectrogram | Back to title | Switch to level meter |
| Level meter | Back to title | Switch to spectrogram |

- **Spectrogram**: the last ~5.5 seconds of sound. Low frequencies are at the bottom, 5.2 kHz is
  at the top, and the colour runs from black (quiet) through blue, red and yellow to white (loud).
- **Level meter**: RMS level with a peak marker that holds for a second.

Levels are in **dBFS**, decibels below the loudest signal the microphone can report. They are not
calibrated sound pressure levels (dB SPL), so don't use them for hearing safety. A quiet room reads
about -57.

## Building

1. Install the [pioarduino IDE](https://marketplace.visualstudio.com/items?itemName=pioarduino.pioarduino-ide)
   extension in VS Code and open this folder.
2. Plug in the board. If it isn't on `COM7`, change `upload_port` and `monitor_port` in `platformio.ini`.
3. Click **Upload**, or from PowerShell:

```powershell
pio run                        # build
pio run -t upload              # build and flash
pio device monitor             # serial output at 115200
```

`pio` may not be on your PATH. It is in `penv\Scripts` under your PlatformIO core directory.

If uploads fail, lower `upload_speed` to 750000, 500000 or 115200. The board doesn't officially
support 921600.

Flashing replaces the factory firmware. To go back, build the FactoryTest example linked above.

## Extending it

See [AGENTS.md](AGENTS.md) for the pin map, power rails, library notes and code layout.

## License

[MIT](LICENSE)
