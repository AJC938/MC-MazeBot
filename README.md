# MC MazeBot — Autonomous Maze & Line-Following Robot

<p align="center">
  <img src="assets/images/cover.jpg" alt="MC MazeBot presentation cover" width="100%">
</p>

**Team:** MC · **Category:** Robotics & Embedded Systems · **Controller:** ESP32-S3

MC MazeBot is a custom two-wheel differential-drive robot designed and assembled for a university robotics competition. It combines a custom 3D-printed body, embedded motor control, infrared and ultrasonic sensing, autonomous navigation, and a local browser-based calibration dashboard.

The firmware provides two separate operating modes: **maze navigation** and **line following**.

## Robot at a glance

| Subsystem | Implementation |
|---|---|
| Main controller | ESP32-S3 development board |
| Motor driver | L298N dual H-bridge |
| Drive | Two TT DC geared motors and wheels |
| Maze sensing | Front HC-SR04 ultrasonic sensor + left-side digital IR sensor |
| Line sensing | Four-channel digital IR array (YL-70) |
| Battery | Two 18650 cells in series (2S) |
| Mechanical design | Custom 3D-printed chassis and battery holder |
| Firmware | C++ · Arduino framework · PlatformIO |

## Navigation modes

### Maze navigation — left-priority wall following

The maze controller uses a finite-state machine and prioritizes the left side:

1. Detect and confirm a left-side opening, move into it, then make a calibrated left turn.
2. When the front is blocked, stop and settle before checking the left side.
3. If left is blocked, turn right and take fresh ultrasonic readings.
4. If the right turn also leads to a blocked path, perform a U-turn.
5. Enter the new corridor and temporarily suppress repeated opening detections.

The front distance is filtered using the median of three ultrasonic samples. The left IR opening is time-confirmed. Turns are calibrated by time because this build does not use wheel encoders.

**Algorithm scope:** local left-priority wall following. This firmware does not implement Flood Fill, global maze mapping, or shortest-path planning.

### Line following — four sensors + PID

The line follower reads four digital IR channels arranged across the robot. The firmware estimates the line's lateral position using the active sensor positions, calculates PID correction, and adjusts the two motor commands differentially.

It also includes speed reduction as line error increases, recovery rotation toward the last known line direction when the line is lost, and finish-square detection when all four sensors detect black for the configured confirmation interval, followed by a short forward movement into the finish area.

Default PID tuning values in the source are **Kp = 4.0, Ki = 0.0, Kd = 25.0**. They are adjustable starting values, not measured performance claims.

## Physical build and design

<p align="center">
  <img src="assets/images/project-gallery.jpg" alt="Physical MazeBot prototype, SolidWorks CAD view, electronics and calibration dashboard" width="100%">
</p>

The robot uses a custom printed chassis with a two-wheel drive layout, front sensing, and a 2-cell battery holder. The gallery combines real prototype photography with CAD, electronics, and dashboard evidence.

The cover is a presentation visual based on the physical robot; it is not a photograph of a competition run.

## Firmware and calibration

The actual ESP32-S3 firmware source is available in [the PlatformIO source bundle](firmware/MC-MazeBot-ESP32S3-source.zip). It contains `src/main.cpp`, `src/web_page.h`, and `platformio.ini`.

Build from the extracted source folder:

```bash
pio run
```

Upload and open the serial monitor:

```bash
pio run -t upload
pio device monitor
```

Serial monitor speed: **115200 baud**.

### Calibration dashboard

The firmware can host a local Wi-Fi calibration page at `http://192.168.4.1` when training mode is enabled. The dashboard exposes sensor readings, line-error plotting, PID and maze parameters, motor tests, and parameter save/reload through ESP32 Preferences.

The supplied source sets `COMPETITION_MODE = true`, which disables Wi-Fi. Keep that setting enabled for the competition configuration. Change the development access-point password before enabling the dashboard outside a private test environment.

See the [firmware pin map](docs/pin-map.md), [control logic](docs/control-logic.md), and [hardware notes](docs/hardware-notes.md).

## Mechanical CAD files

The supplied design package includes individual SolidWorks part models for the ESP32-S3 module, L298N driver, ultrasonic and IR sensors, TT motor, wheel, 2-cell battery holder, and power switch.

The editable native `.SLDPRT` files and a complete `.SLDASM` assembly are not included in this repository revision yet. The gallery provides visual references to the CAD work. See [CAD notes](hardware/cad/README.md).

## Competition status and limitations

The team has completed its competition participation. No race video or verified timing/ranking measurements are currently available here, so no score, time, or placement is claimed. A competition video can be added when available.

Timed turns are sensitive to battery voltage, motor variation, traction, and calibration. The project is presented as a working prototype, not as a globally mapping or shortest-path maze solver.

---

**Team MC · Robotics & Embedded Systems**
