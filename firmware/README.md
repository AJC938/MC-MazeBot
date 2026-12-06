# ESP32-S3 Firmware

Download [MC-MazeBot-ESP32S3-source.zip](MC-MazeBot-ESP32S3-source.zip). The archive contains:

- `platformio.ini` — ESP32-S3 PlatformIO target configuration
- `src/main.cpp` — maze navigation, line following, sensor acquisition and motor control
- `src/web_page.h` — embedded local calibration dashboard

Extract the archive into a working folder, open it in VS Code with PlatformIO, and build:

```bash
pio run
```

Upload and monitor:

```bash
pio run -t upload
pio device monitor
```

Serial monitor speed: **115200 baud**.
