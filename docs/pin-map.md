# Firmware Pin Map

The following assignments are read from the supplied `src/main.cpp`. Verify them against the final physical wiring before changing connections.

| Signal | ESP32-S3 GPIO | Notes |
|---|---:|---|
| L298N ENA | 9 | Left motor PWM enable |
| L298N IN1 | 10 | Left motor direction |
| L298N IN2 | 11 | Left motor direction |
| L298N ENB | 12 | Right motor PWM enable |
| L298N IN3 | 13 | Right motor direction |
| L298N IN4 | 14 | Right motor direction |
| HC-SR04 TRIG | 15 | Trigger output |
| HC-SR04 ECHO | 16 | Echo input; reduce 5 V to a safe 3.3 V input level |
| Left wall IR | 17 | Maze mode |
| Line IR channel 1 | 4 | Left-to-right sensor order, viewed from behind |
| Line IR channel 2 | 5 | Second channel |
| Line IR channel 3 | 6 | Third channel |
| Line IR channel 4 | 7 | Rightmost channel |
| BOOT / start button | 0 | Active LOW; uses INPUT_PULLUP |

The line-array channels are digital inputs. Sensor polarity and lateral channel positions are configurable in the firmware.
