# MC-MazeBot

An Arduino-based robot that follows a track through a line maze and chooses branches with a left-hand rule. The project includes firmware, wiring and algorithm diagrams, a printable chassis model, and a small example maze.

> **Scope:** This is a complete starter design built from scratch. It targets an Arduino Uno/Nano, three analog reflectance sensors, and a TB6612FNG dual motor driver. It is designed for a high-contrast line maze; it does not map arbitrary wall mazes.

## Features

- PID-style line tracking with adjustable gains and sensor calibration.
- Branch decisions in left, straight, right, then U-turn order.
- Configurable pins, motor polarity, speed, and turn timing.
- Serial diagnostics for sensor readings and branch choices.
- OpenSCAD chassis source and project diagrams in `cad/` and `docs/`.

## Hardware

| Part | Suggested component | Notes |
| --- | --- | --- |
| Controller | Arduino Uno or Nano | 5 V logic |
| Sensors | 3-channel analog reflectance array | Left, center, right; mount 5–10 mm above the track |
| Motor driver | TB6612FNG | Set `STBY` high; do not power motors from the Arduino 5 V pin |
| Motors | 2 geared DC motors | Match the chassis and battery voltage |
| Power | Battery pack suited to motors | Join battery and logic grounds |
| Chassis | `cad/mazebot_chassis.scad` | Open in OpenSCAD; adjust dimensions before printing |

See [the wiring diagram](docs/wiring.svg) before connecting hardware.

## Wiring

The default pin map is in `firmware/arduino/maze_bot.ino`.

| Arduino | TB6612FNG / sensor |
| --- | --- |
| D4, D7 | AIN1, AIN2 (left motor direction) |
| D5 (PWM) | PWMA (left motor speed) |
| D8, D12 | BIN1, BIN2 (right motor direction) |
| D6 (PWM) | PWMB (right motor speed) |
| D9 | STBY |
| A0, A1, A2 | Left, center, right sensor outputs |
| GND | Driver GND and sensor GND |

Connect the motor battery to `VM` on the driver and a regulated logic supply to `VCC`. Keep grounds common. Verify motor polarity with wheels raised before running on a track.

## Build and tune

1. Assemble the chassis and position the sensor bar ahead of the wheel axle.
2. Wire the controller and driver using the table above.
3. Open `firmware/arduino/maze_bot.ino` in Arduino IDE, select the board and port, and upload.
4. Open Serial Monitor at **115200 baud**. Move each sensor over the dark line and light surface. The values should separate clearly.
5. Set `LINE_THRESHOLD` to a value between the measured dark and light readings. If your sensors report lower values on dark, set `DARK_IS_HIGH` to `false`.
6. Start with `BASE_SPEED` around 90 and tune `KP`, `KI`, and `KD` on a simple straight track.
7. Tune `TURN_MS` on a right-angle junction. The robot assumes intersections have a visible branch on the corresponding side sensor.

The firmware uses a timing-based turn and then reacquires the line. Surface, wheel, battery, and sensor differences affect the needed speed and timing. Test at low speed and keep a hand near the power switch.

## Maze rule and limitations

At a detected junction, the robot prefers **left → straight → right → U-turn**. This is a left-hand rule for connected line mazes whose branches can be sensed by the three-sensor bar. It does not guarantee the shortest route, identify a destination, or solve loops in every maze. Use walls or a larger sensor array plus a mapping algorithm for cell mazes with no continuous guide line.

See [the decision flow](docs/algorithm.svg) and [the example track](examples/line_maze.txt).

## Repository layout

```text
MC-MazeBot/
├── cad/                 OpenSCAD chassis source
├── docs/                Wiring and algorithm diagrams
├── examples/            Example line-maze layout
└── firmware/arduino/     Arduino firmware
```

## License

Released under the MIT License. See [LICENSE](LICENSE).
