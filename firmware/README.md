# ESP32-S3 Firmware

The actual project firmware and PlatformIO configuration are in the repository root:

- `src/main.cpp` — maze navigation, line following, sensor acquisition and motor control.
- `src/web_page.h` — embedded local calibration dashboard.
- `platformio.ini` — ESP32-S3 Arduino framework target.

Build from the root with `pio run`. Upload with `pio run -t upload` and monitor at 115200 baud.
