# Firmware source status

The repository currently contains `MC-MazeBot-ESP32S3-source.zip`, but it is truncated and cannot be extracted. Its first ZIP entry declares a 10,522-byte compressed payload; the entire file is only 7,498 bytes, and the central directory/end record is missing. Standard ZIP readers report an invalid archive.

As a result, `src/main.cpp`, `src/web_page.h`, and `platformio.ini` are not available for review from this copy. The README and documentation describe the intended source package, not files verified in the current archive. The project cannot be built until the original complete PlatformIO archive is restored.

## Build workflow after the source archive is restored

Extract the complete project, open its root folder in VS Code with PlatformIO, and run:

```bash
pio run
pio run -t upload
pio device monitor
```

Serial monitor speed was previously documented as 115200 baud; confirm it in the restored firmware before use.
