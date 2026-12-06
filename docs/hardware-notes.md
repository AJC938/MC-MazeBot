# Hardware Notes

> **Source verification pending:** The repository's firmware archive is incomplete and cannot be extracted. These component descriptions and electrical notes are retained from the existing project documentation; verify them against the actual modules and wiring before connecting power.

## Main hardware

- ESP32-S3 development board.
- L298N dual H-bridge motor driver.
- Two TT DC geared motors and wheels.
- Front HC-SR04 ultrasonic sensor.
- One digital IR sensor for left-wall detection in maze mode.
- Four-channel digital IR array (YL-70) for line following.
- Two 18650 cells connected in series (2S).
- Custom 3D-printed chassis and battery holder.

## Electrical cautions

- HC-SR04 ECHO is nominally a 5 V signal. The firmware comments call for a resistor divider (1 kΩ + 2 kΩ) before ESP32-S3 GPIO16. Verify the physical divider.
- ESP32-S3 GPIOs are not 5 V tolerant. Never connect 5 V directly to a GPIO or the 3V3 rail.
- Keep a common signal ground between controller, sensor modules, and motor driver where required.
- Do not assume the L298N module's onboard 5 V regulator can power the ESP32-S3. Verify the exact module, jumper configuration, loaded voltage, and current capability.
- A 2S 18650 pack is approximately 7.4 V nominal and 8.4 V fully charged. Verify polarity and pack voltage before connecting.
- Avoid simultaneously powering the development board from USB and an external rail unless its power-path behavior is known.

Verify the final wiring and supply rails on the assembled robot before applying power.
