# ESP32-S3 firmware

The PlatformIO project in this directory contains the source used for maze navigation, line following, motor control, sensor reading, and the embedded Arabic calibration page.

| File | Purpose |
| --- | --- |
| `platformio.ini` | ESP32-S3 DevKitC-1 target and Arduino framework settings |
| `src/main.cpp` | GPIO configuration, parameter defaults, maze state machine, line PID, Wi-Fi mode, and web API |
| `src/web_page.h` | Embedded Arabic right-to-left calibration dashboard |
| `MC-MazeBot-ESP32S3-source.zip` | Portable archive of the same project files |

## Build and upload

Install PlatformIO Core, then run from this directory:

```bash
pio run
pio run -t upload
pio device monitor
```

The serial monitor is configured for **115200 baud**. The PlatformIO environment uses `espressif32`, board `esp32-s3-devkitc-1`, and the Arduino framework.

Build check: `pio run` completed successfully for `esp32-s3-devkitc-1` with PlatformIO Core 6.2.0.

## Training dashboard

`COMPETITION_MODE` is `true` by default, so Wi-Fi and the web server are disabled. Set it to `false` for training to start the `MazeBot` access point and serve the page at `http://192.168.4.1`. Change the source's default access-point password before enabling training on shared hardware.

The dashboard can read live status, change parameters, run motor tests, restore defaults, and save/reload values through ESP32 Preferences. The current source keeps maze and line-following modes separate.
