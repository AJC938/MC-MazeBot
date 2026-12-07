<p align="center">
  <img src="assets/images/cover.jpg" alt="MC MazeBot SolidWorks assembly on a charcoal and green project cover" width="100%">
</p>

# MC | MazeBot

*Autonomous Maze & Line-Following Robot*

Team MC's MazeBot is a two-wheel robot built for maze navigation and line following. The project combines an ESP32-S3 controller, infrared and ultrasonic sensors, an L298N motor driver, a custom 3D-printed body, and a local calibration dashboard.

## Physical robot gallery

<table>
  <tr>
    <td width="50%"><img src="assets/images/robot-front.jpg" alt="Front and top view of the assembled green MazeBot with its sensors, batteries, and chassis"></td>
    <td width="50%"><img src="assets/images/robot-side.jpg" alt="Three-quarter side view of the assembled MazeBot on the workbench"></td>
  </tr>
  <tr>
    <td align="center"><b>Front / top view</b></td>
    <td align="center"><b>Assembled prototype · three-quarter view</b></td>
  </tr>
</table>

<p align="center">
  <img src="assets/images/electronics-layout.jpg" alt="Top-down view of the real MazeBot hardware, motor driver, controller, wiring, batteries, and wheels" width="72%">
</p>
<p align="center"><b>Electronics and wiring layout</b></p>

The images are cropped from the team's original photographs. The dashboard crop removes the phone status and browser bars; the SolidWorks views are cropped to the model area. The original robot, wire colors, CAD geometry, Arabic labels, and dashboard readings are preserved.

## Project overview and engineering objectives

MazeBot has two separate operating modes selected at startup: maze navigation and line following. The maze mode follows the left wall using local sensor readings. The line mode tracks a dark line with four digital IR channels and PID correction. The modes do not transition automatically.

The project focuses on integrating sensing, differential-drive motion, a custom printed chassis, and a browser-based tool for calibrating the robot. No verified race time, accuracy, ranking, or competition placement is claimed.

## Main hardware components

| Subsystem | Component |
| --- | --- |
| Controller | ESP32-S3 development board; PlatformIO target `esp32-s3-devkitc-1` |
| Motor driver | L298N dual H-bridge |
| Drive | Two TT DC geared motors and wheels |
| Maze sensors | Front HC-SR04 ultrasonic sensor and separate left-side digital IR sensor |
| Line sensor | YL-70 four-channel digital IR array |
| Power | Two 18650 cells in series (2S) |
| Mechanical build | Custom 3D-printed robot body and battery holder |

## Mechanical design and SolidWorks references

The robot body and assembly were designed in SolidWorks. These are cropped screenshots of the model, not editable CAD files.

<table>
  <tr>
    <td width="58%"><img src="assets/images/cad-isometric.jpg" alt="Clean isometric SolidWorks view of the complete MazeBot assembly"></td>
    <td width="42%"><img src="assets/images/cad-side-view.jpg" alt="Side profile of the MazeBot SolidWorks assembly, cropped from a monitor photograph"></td>
  </tr>
  <tr>
    <td align="center"><b>Assembly · isometric view</b></td>
    <td align="center"><b>Assembly · side view</b></td>
  </tr>
</table>

Native `.SLDPRT` / `.SLDASM` files and STEP exports were not included with the supplied code package. See [CAD notes](hardware/cad/README.md).

## System architecture

![System architecture: four-channel line IR, left wall IR, front HC-SR04, ESP32-S3 control, calibration dashboard, L298N, TT motors, and 2S battery](docs/system-architecture.svg)

## Maze navigation

Maze mode uses a local left-priority wall-following state machine:

1. While moving forward, follow the left boundary. A left-side opening must remain open for the configured confirmation time.
2. At a confirmed left opening, move forward to clear the junction, then make a timed left turn.
3. If the front HC-SR04 reports less than `FRONT_STOP_CM` (default **7 cm**), stop and settle before checking the left side.
4. If the left is blocked, turn right and take fresh ultrasonic readings. Continue if the right path is above `FRONT_OPEN_CM` (default **15 cm**); otherwise make a second right turn for a U-turn.
5. Enter the corridor and temporarily ignore repeated left-opening detections.

The controller uses a median of the latest three ultrasonic samples. It has no wheel encoders, global maze map, Flood Fill, or shortest-path planner. Timed turns depend on calibration, battery voltage, traction, and the individual motors. See [control logic](docs/control-logic.md).

## Line following and PID control

The four digital sensors are read from left to right, as viewed from behind the robot. The controller estimates line position from the average position of sensors detecting black, then applies differential motor commands.

Firmware defaults are `Kp = 4.0`, `Ki = 0.0`, `Kd = 25.0`; base speed is **150**, minimum corner speed is **90**, and PID updates every **5 ms**. Speed decreases as line error increases. If the line is lost, the robot spins toward its last known line position and reverses its search direction every **1500 ms**. Four black sensors held for **300 ms**, after a **2500 ms** start-square ignore interval, trigger the finish state; it then advances for **350 ms** before stopping.

These are source defaults, not measured performance results. The dashboard can change them. See [line-following logic](docs/control-logic.md).

## Calibration dashboard

<p align="center">
  <img src="assets/images/calibration-dashboard.jpg" alt="Arabic MazeBot calibration dashboard with four IR indicators, line position, front distance, left IR status, error chart, mode tabs, and stop control" width="48%">
</p>

The dashboard is served by the ESP32-S3 only when `COMPETITION_MODE` is `false`. In the supplied source it defaults to `true`, which disables Wi-Fi. In training mode, connect to the robot's `MazeBot` access point and open `http://192.168.4.1`. The page shows sensor state, line position and error history, and exposes line, maze, sensor, and advanced settings. Changes apply immediately; use **Save** to store them in ESP32 Preferences.

Change the firmware's default access-point password before enabling training mode on shared hardware. The cropped screenshot preserves the original Arabic labels and displayed values.

## Firmware structure and build

The source is available in the repository and as a ZIP package:

```text
firmware/
├── platformio.ini
├── src/
│   ├── main.cpp
│   └── web_page.h
└── MC-MazeBot-ESP32S3-source.zip
```

With PlatformIO Core installed, run these commands from `firmware/`:

```bash
pio run
pio run -t upload
pio device monitor
```

The serial monitor runs at **115200 baud**. The PlatformIO environment targets the ESP32-S3 DevKitC-1 using the Arduino framework. See [firmware notes](firmware/README.md).

## Pin mapping and wiring

These assignments are read directly from `firmware/src/main.cpp`. Confirm the physical wiring before powering the robot.

| Signal | ESP32-S3 GPIO | Firmware use |
| --- | ---: | --- |
| L298N ENA | 9 | Left motor PWM enable |
| L298N IN1 / IN2 | 10 / 11 | Left motor direction |
| L298N ENB | 12 | Right motor PWM enable |
| L298N IN3 / IN4 | 13 / 14 | Right motor direction |
| HC-SR04 TRIG / ECHO | 15 / 16 | Trigger / echo; ECHO requires 5 V to 3.3 V level reduction |
| Left wall IR | 17 | Maze-mode wall/opening detection |
| YL-70 channels 1–4 | 4, 5, 6, 7 | Digital line sensors, left to right from behind |
| BOOT / start button | 0 | Active LOW with `INPUT_PULLUP` |

The source comments specify powering the YL-70 array from **3.3 V** and using a resistor divider on the HC-SR04 ECHO line. GPIO0 is a boot strapping pin; follow the board's boot behavior when using it as a start button. See [pin map](docs/pin-map.md) and [hardware notes](docs/hardware-notes.md).

## Competition participation and limitations

The source contains a competition mode, but the repository does not include verified results, rankings, race footage, or measured performance. No outcome is claimed. Maze navigation is local wall following rather than global planning, and the timed turns require calibration for the particular robot and course.
