# MC MazeBot — Autonomous Maze & Line-Following Robot

<p align="center">
  <img src="assets/images/cover.jpg" alt="Team MC MazeBot project cover" width="100%">
</p>

**Team:** MC · **Category:** Robotics & Embedded Systems · **Controller:** ESP32-S3

MC MazeBot is a custom two-wheel differential-drive robot designed and assembled for a university robotics competition. It combines a 3D-printed mechanical body, ESP32-S3 embedded control, infrared and ultrasonic sensing, two DC drive motors, autonomous navigation, and a local browser-based calibration dashboard.

The firmware supports two separate modes: **maze navigation** using left-priority wall-following logic, and **line following** using a four-channel IR array with PID control.

## Robot at a glance

| Subsystem | Implementation |
|---|---|
| Main controller | ESP32-S3 development board |
| Motor driver | L298N dual H-bridge |
| Drive | Two TT DC geared motors and wheels |
| Maze sensing | Front HC-SR04 ultrasonic sensor + left-side digital IR sensor |
| Line sensing | Four-channel digital IR array (YL-70) |
| Battery | Two 18650 cells in series (2S) |
| Mechanical design | Custom 3D-printed chassis and battery holder; SolidWorks design work |
| Firmware | C++ · Arduino framework · PlatformIO |

## Navigation modes

### Maze navigation — left-priority wall following

The maze controller uses a finite-state machine and prioritizes the left side:

1. Detect and confirm a left-side opening, move into it, then make a calibrated left turn.
2. When the front is blocked, stop and settle before checking the left side.
3. If left is blocked, turn right and take fresh ultrasonic readings.
4. If the right turn also leads to a blocked path, perform a U-turn.
5. Enter the new corridor and temporarily suppress repeated opening detections.

Front distance is filtered using the median of three ultrasonic samples. The left IR opening is time-confirmed. Turns are calibrated by time because this build does not use wheel encoders.

**Algorithm scope:** local left-priority wall following. This firmware does not implement Flood Fill, global maze mapping, or shortest-path planning.

### Line following — four sensors + PID

The line follower reads four digital IR channels arranged across the robot. The firmware estimates the line's lateral position from the active sensor positions, calculates PID correction, and adjusts the two motor commands differentially.

It also reduces speed as line error increases, searches toward the last known line direction when the line is lost, and detects the finish square when all four sensors detect black for the configured confirmation interval.

Default PID values are **Kp = 4.0, Ki = 0.0, Kd = 25.0**. These are firmware defaults, not measured performance claims.

## Physical build and design

<p align="center">
  <img src="assets/images/project-gallery.jpg" alt="MC MazeBot physical prototype and SolidWorks design gallery" width="100%">
</p>

### CAD design

![SolidWorks CAD isometric view](assets/images/cad-isometric-view.jpg)

### Electronics layout

![ESP32-S3, L298N and sensor wiring layout](assets/images/electronics-layout.jpg)

### Calibration interface

![Local robot calibration dashboard](assets/images/calibration-dashboard.jpg)

The calibration dashboard can be served by the ESP32-S3 at `http://192.168.4.1` when training mode is enabled. It exposes sensor readings, line-error plotting, PID and maze parameters, and parameter save/reload through ESP32 Preferences.

The supplied firmware sets `COMPETITION_MODE = true`, which disables Wi-Fi. Change the development access-point password before enabling the dashboard outside a private test environment.

## Firmware

The ESP32-S3 PlatformIO source package is available at [firmware/MC-MazeBot-ESP32S3-source.zip](firmware/MC-MazeBot-ESP32S3-source.zip). It contains `src/main.cpp`, `src/web_page.h`, and `platformio.ini`.

Extract it into a working folder and run:

```bash
pio run
pio run -t upload
pio device monitor
```

Serial monitor speed: **115200 baud**.

See the [firmware pin map](docs/pin-map.md), [control logic](docs/control-logic.md), and [hardware notes](docs/hardware-notes.md).

## CAD files

The original design work includes individual SolidWorks parts for the ESP32-S3 module, L298N driver, ultrasonic and IR sensors, TT motor, wheel, 2-cell battery holder, and power switch. The native `.SLDPRT` parts and complete `.SLDASM` assembly are not included in this revision; the images above are visual references, not editable CAD files.

## Competition status

The team has completed its competition participation. No race video or verified timing/ranking data is currently available, so no score, time, or placement is claimed. Competition footage can be added later.

Timed turns are sensitive to battery voltage, motor variation, traction, and calibration. This is a working prototype using local wall-following logic, not a globally mapping or shortest-path maze solver.

---

**Team MC · Robotics & Embedded Systems**
