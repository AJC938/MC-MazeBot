# Control Logic

> **Source verification pending:** The current firmware archive is truncated, so the implementation could not be compared with these previously documented behaviors. Treat this page as a record of the existing project notes until the original source is restored.

The project documentation describes the ESP32-S3 firmware as a finite-state machine. Maze navigation and line following are separate operating modes.

## Maze navigation

The main states include `FORWARD`, `LEFT_APPROACH`, `TURN_LEFT`, `ENTER_CORRIDOR`, `FRONT_BLOCKED`, `TURN_RIGHT`, `CHECK_RIGHT`, and `TURN_BACK`.

- While moving forward, the robot follows the left boundary and watches for a time-confirmed opening.
- At a confirmed left opening, it advances into the opening and executes a calibrated timed turn.
- When the front is blocked, it stops and settles before checking the left side.
- If left is blocked, it turns right and takes fresh ultrasonic measurements.
- If the path after the right turn is also blocked, it performs a U-turn.
- A corridor-entry phase and a left-turn streak guard help reduce repeated decisions at the same junction.

The front distance uses the median of three ultrasonic readings. Turn durations are calibrated in milliseconds; no wheel encoders are used.

This is a local left-priority wall-following strategy, not a global maze map, Flood Fill, or shortest-path planner.

## Line following

The line follower samples four digital IR channels and estimates lateral line position from the average position of sensors detecting black.

The controller calculates PID correction from the configured gains, reduces base speed as the absolute line error grows, and applies differential motor commands.

When all sensors lose the line, the firmware rotates toward the last known line direction and changes its search direction after the configured timeout.

A sustained all-black reading, after the configured start-square ignore interval, is treated as the finish square. The robot advances into the square and stops.

## Calibration dashboard

When `COMPETITION_MODE` is false, the ESP32-S3 hosts a local access point and serves the dashboard. PID gains, motor speeds, turn durations, sensor polarity and positions, line-loss behavior, and maze thresholds can be adjusted. Saved values are stored using ESP32 Preferences.
