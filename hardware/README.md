# Hardware Overview

MC MazeBot is a two-wheel differential-drive robot. The ESP32-S3 reads four line-following IR channels, a separate left-side IR wall sensor, and a front ultrasonic sensor. It sends direction and PWM signals to the L298N motor driver, which drives the two TT DC motors.

See [the firmware pin map](../docs/pin-map.md), [hardware notes](../docs/hardware-notes.md), and [CAD documentation](cad/README.md).
