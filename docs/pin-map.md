# Firmware Pin Map

Assignments below match `firmware/src/main.cpp`. Confirm the physical wiring before changing connections or applying power.

| Signal | ESP32-S3 GPIO | Notes |
|---|---:|---|
| L298N ENA | 9 | Left motor PWM enable |
| L298N IN1 | 10 | Left motor direction |
| L298N IN2 | 11 | Left motor direction |
| L298N ENB | 12 | Right motor PWM enable |
| L298N IN3 | 13 | Right motor direction |
| L298N IN4 | 14 | Right motor direction |
| HC-SR04 TRIG | 15 | Trigger output |
| HC-SR04 ECHO | 16 | Echo input; source comment specifies a 1 kΩ + 2 kΩ resistor divider |
| Left wall IR | 17 | Maze mode |
| Line IR channel 1 | 4 | Left-to-right sensor order, viewed from behind |
| Line IR channel 2 | 5 | Second channel |
| Line IR channel 3 | 6 | Third channel |
| Line IR channel 4 | 7 | Rightmost channel |
| BOOT / start button | 0 | Active LOW; uses INPUT_PULLUP |

The line-array channels are digital inputs. Sensor polarity and lateral channel positions are configurable in the firmware.

The BOOT button on GPIO0 is active LOW with `INPUT_PULLUP`; GPIO0 is also an ESP32-S3 boot strapping pin. The source comments specify powering the YL-70 array from 3.3 V so its outputs stay within ESP32-S3 input limits.
