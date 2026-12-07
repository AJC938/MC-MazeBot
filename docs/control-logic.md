# Control Logic

The ESP32-S3 firmware implements maze navigation and line following as separate states. The BOOT button starts line mode when at least three line sensors detect black; otherwise it starts maze mode. The modes do not transition automatically.

## Maze navigation

The main states include `FORWARD`, `LEFT_APPROACH`, `TURN_LEFT`, `ENTER_CORRIDOR`, `FRONT_BLOCKED`, `TURN_RIGHT`, `CHECK_RIGHT`, and `TURN_BACK`.

- While moving forward, the robot steers to hug the left boundary and confirms an IR opening for `IR_OPEN_CONFIRM_MS` (default 250 ms).
- At a confirmed left opening, it advances for up to `LEFT_CLEAR_MS` (default 180 ms), then makes a timed left turn using `TURN_LEFT_90_MS` (default 330 ms), with settling pauses.
- If front distance falls below `FRONT_STOP_CM` (default 7 cm), it brakes and waits `SETTLE_MS` (default 120 ms) before checking the left side.
- If left is blocked, it turns right and takes three fresh ultrasonic measurements. A distance above `FRONT_OPEN_CM` (default 15 cm) continues into the corridor; otherwise a second right turn makes a U-turn.
- `ENTER_CORRIDOR_MS` (default 350 ms) suppresses repeated opening detections after a turn. A left-turn streak limit helps avoid repeated turns in one spot.

The front distance uses the median of three ultrasonic readings. Turn durations are calibrated in milliseconds; no wheel encoders are used.

This is a local left-priority wall-following strategy, not a global maze map, Flood Fill, or shortest-path planner. Turns are time-calibrated; the robot has no wheel encoders.

## Line following

The line follower samples four digital IR channels and estimates lateral line position from the average position of sensors detecting black. Default channel positions are −25, −7.5, +7.5, and +25 mm from the robot center.

The default PID gains are `Kp = 4.0`, `Ki = 0.0`, and `Kd = 25.0`; the controller updates every 5 ms. Base speed starts at 150, slows with line error, and has a minimum of 90. Differential motor commands apply the correction.

When all sensors lose the line, the firmware rotates toward the last known line direction and reverses its search direction every 1500 ms.

A sustained all-black reading for 300 ms, after the 2500 ms start-square ignore interval, is treated as the finish square. The robot advances for 350 ms and then returns to idle.

## Calibration dashboard

When `COMPETITION_MODE` is false, the ESP32-S3 hosts the `MazeBot` access point and serves the dashboard at `http://192.168.4.1`. PID gains, motor speeds, turn durations, sensor polarity and positions, line-loss behavior, and maze thresholds can be adjusted. Saved values are stored using ESP32 Preferences. The supplied source sets `COMPETITION_MODE = true`, which disables Wi-Fi by default.
