<p align="center">
  <img src="assets/images/cover.jpg" alt="MC MazeBot project cover featuring a photograph of the prototype electronics" width="100%">
</p>

# MC | MazeBot

*Autonomous Maze & Line-Following Robot*

Team MC's two-wheel robotics project combines maze navigation, line following, embedded motor control, and a local calibration dashboard. This repository documents the physical prototype and the firmware package currently published here.

> **Firmware audit status:** `firmware/MC-MazeBot-ESP32S3-source.zip` is truncated and cannot be opened as a ZIP archive. The documentation below reflects the project notes already in this repository and the supplied project brief. Pin assignments, parameter defaults, and implementation details have not been independently checked against firmware source in this revision. See [firmware status](firmware/README.md).

## Physical robot gallery

The available standalone photograph shows the electronics mounted in the prototype. It is a small 220 × 214 px source, so fine wiring detail is limited.

<p align="center">
  <img src="assets/images/electronics-layout.jpg" alt="Top-down close-up photograph of the MazeBot prototype electronics, wiring, and printed body" width="48%">
</p>

The repository also contains a low-resolution [project preview composite](assets/images/project-gallery.jpg). It is included as an additional reference; it is not a substitute for individual robot views. No original full-resolution front/top or side photographs were available in the workspace for this audit.

## Project overview and objectives

MazeBot is documented as a differential-drive robot for two tasks: navigating a wall maze with left-priority decisions and following a line with a four-channel infrared array. The project also includes a browser-based dashboard intended for local sensor and controller calibration.

The design objective is to combine sensing, motion control, mechanical packaging, and calibration in a compact student-built robot. No verified run time, accuracy, placement, or other performance result is published here.

## Main hardware components

The project brief and existing repository documentation identify these components:

| Subsystem | Documented hardware |
| --- | --- |
| Controller | ESP32-S3 development board |
| Motor driver | L298N dual H-bridge |
| Drive | Two TT DC geared motors and wheels |
| Maze sensing | Front HC-SR04 ultrasonic sensor and separate left-side IR sensor |
| Line sensing | Four-channel digital IR array |
| Power | Two 18650 cells in series (2S) |
| Chassis | Custom 3D-printed robot body and battery holder |

These are project-record details; the damaged firmware package prevents source-level confirmation of the pin configuration and active sensor polarity.

## Mechanical design and SolidWorks references

The project notes describe a custom printed body and battery holder designed in SolidWorks. The available [isometric CAD preview](assets/images/cad-isometric-view.jpg) is a low-resolution reference image, not an editable model.

No native SolidWorks parts or assemblies, CAD side-view image, or higher-resolution CAD screenshot were available in the repository or workspace during this audit. See [CAD notes](hardware/cad/README.md).

## System architecture

The following diagram summarizes the subsystem relationships described in the project notes. It does not replace a source-verified pin-level schematic.

![MazeBot system architecture showing IR and ultrasonic sensing, ESP32-S3 control, L298N motor drive, 2S battery, and the training dashboard](docs/system-architecture.svg)

## Maze navigation

Existing project notes describe a local, left-priority wall-following state machine. They describe a left-side IR sensor for opening detection and a front ultrasonic sensor for checking the corridor. The notes do not describe global maze mapping, Flood Fill, or shortest-path planning.

Because the firmware source archive is unreadable, these behavior details have not been rechecked against the implementation in this audit. See [control logic notes](docs/control-logic.md).

## Line following and PID control

The repository describes a four-channel IR line follower with PID correction and differential motor commands. The documented controller also includes line-loss recovery and finish-square handling. The exact channel arrangement, constants, and behavior remain unverified until a valid firmware source archive is available.

## Calibration dashboard

The available [dashboard screenshot](assets/images/calibration-dashboard.jpg) is a low-resolution mobile capture; its displayed values have not been altered. Existing project notes describe a local ESP32-S3 dashboard for training/calibration mode and state that it is available only when the firmware configuration enables it. The current configuration could not be checked because the firmware archive is damaged.

## Firmware structure and build

The repository includes a firmware archive and a [firmware README](firmware/README.md), but the archive is incomplete: its first file header declares 10,522 compressed bytes while the entire archive is 7,498 bytes, and the ZIP directory/end record is absent. Extraction fails, so the source files and `platformio.ini` cannot be inspected and a PlatformIO build cannot be verified.

Please replace the archive with the original, complete ESP32-S3 PlatformIO project before relying on this documentation for firmware setup or operation. No firmware logic has been changed in this audit.

## Pin mapping and wiring

See [the existing pin map](docs/pin-map.md) and [hardware notes](docs/hardware-notes.md). The pin table is retained from repository documentation but is explicitly marked unverified; do not use it as a wiring authority until it can be checked against a valid firmware source package and the assembled robot.

## Competition participation and limitations

Competition details, results, and measured performance data were not available for verification. This README makes no claim about rankings or performance. The design notes describe timed turns and local wall-following behavior; any timed motion is sensitive to battery state, motor variation, traction, and calibration.

---

**Team MC · Robotics & Embedded Systems**
