/*
 * MC-MazeBot: three-sensor line-maze solver.
 * Target: Arduino Uno/Nano + TB6612FNG + analog reflectance sensors.
 * Branch priority: left, straight, right, U-turn.
 */

#include <Arduino.h>

// Sensor order is left, center, right.
const uint8_t SENSOR_PINS[3] = {A0, A1, A2};
const bool DARK_IS_HIGH = true;
const int LINE_THRESHOLD = 550;

// TB6612FNG pin map.
const uint8_t AIN1 = 4, AIN2 = 7, PWMA = 5;
const uint8_t BIN1 = 8, BIN2 = 12, PWMB = 6;
const uint8_t STBY = 9;
const bool LEFT_MOTOR_REVERSED = false;
const bool RIGHT_MOTOR_REVERSED = true;

// Tune these values for the robot, battery, and track.
const int BASE_SPEED = 100;
const int MAX_SPEED = 180;
const float KP = 38.0f;
const float KI = 0.0f;
const float KD = 18.0f;
const uint16_t TURN_MS = 210;
const uint16_t REACQUIRE_TIMEOUT_MS = 1000;
const uint16_t JUNCTION_LOCKOUT_MS = 300;

int sensorRaw[3] = {0, 0, 0};
float integral = 0.0f;
float previousError = 0.0f;
uint32_t lastJunctionMs = 0;
uint32_t lastDebugMs = 0;

bool isLine(int value) {
  return DARK_IS_HIGH ? value >= LINE_THRESHOLD : value <= LINE_THRESHOLD;
}

void setMotor(uint8_t in1, uint8_t in2, uint8_t pwm, int speed,
              bool reversed) {
  speed = constrain(speed, -255, 255);
  if (reversed) speed = -speed;
  digitalWrite(in1, speed >= 0 ? HIGH : LOW);
  digitalWrite(in2, speed >= 0 ? LOW : HIGH);
  analogWrite(pwm, abs(speed));
}

void drive(int left, int right) {
  setMotor(AIN1, AIN2, PWMA, left, LEFT_MOTOR_REVERSED);
  setMotor(BIN1, BIN2, PWMB, right, RIGHT_MOTOR_REVERSED);
}

void stopMotors() {
  analogWrite(PWMA, 0);
  analogWrite(PWMB, 0);
}

void readSensors() {
  for (uint8_t i = 0; i < 3; ++i) sensorRaw[i] = analogRead(SENSOR_PINS[i]);
}

bool seesLine(uint8_t index) {
  return isLine(sensorRaw[index]);
}

bool seesAnyLine() {
  return seesLine(0) || seesLine(1) || seesLine(2);
}

// Wide cross-junctions usually illuminate all three sensors. Side-only
// branches can be recognized while the center remains on the incoming line.
bool isJunction() {
  const bool left = seesLine(0), center = seesLine(1), right = seesLine(2);
  return (left && center && right) || (center && (left || right));
}

void turnInPlace(int direction) {
  // direction: -1 left, +1 right, 2 about-face.
  if (direction == -1) drive(-BASE_SPEED, BASE_SPEED);
  else if (direction == 1) drive(BASE_SPEED, -BASE_SPEED);
  else drive(BASE_SPEED, -BASE_SPEED);
  delay(direction == 2 ? TURN_MS * 2 : TURN_MS);

  const uint32_t started = millis();
  while (millis() - started < REACQUIRE_TIMEOUT_MS) {
    readSensors();
    if (seesLine(1)) {
      drive(BASE_SPEED, BASE_SPEED);
      delay(45); // clear the junction before resuming branch detection
      lastJunctionMs = millis();
      integral = 0;
      previousError = 0;
      return;
    }
  }
  stopMotors();
  Serial.println(F("ERROR: line reacquire timeout"));
  while (true) delay(100);
}

void chooseBranch() {
  readSensors();
  const bool left = seesLine(0), center = seesLine(1), right = seesLine(2);
  Serial.print(F("Junction L/C/R="));
  Serial.print(left); Serial.print('/'); Serial.print(center); Serial.print('/');
  Serial.println(right);

  if (left) turnInPlace(-1);
  else if (center) {
    drive(BASE_SPEED, BASE_SPEED);
    delay(80);
    lastJunctionMs = millis();
  } else if (right) turnInPlace(1);
  else turnInPlace(2);
}

void followLine() {
  // Weighted position from the three digitalized sensor states.
  const bool l = seesLine(0), c = seesLine(1), r = seesLine(2);
  float error;
  if (l && !r) error = -1.0f;
  else if (r && !l) error = 1.0f;
  else if (c) error = 0.0f;
  else error = previousError; // carry last correction across small gaps

  integral = constrain(integral + error, -20.0f, 20.0f);
  const float derivative = error - previousError;
  const int correction = (int)(KP * error + KI * integral + KD * derivative);
  const int leftSpeed = constrain(BASE_SPEED + correction, -MAX_SPEED, MAX_SPEED);
  const int rightSpeed = constrain(BASE_SPEED - correction, -MAX_SPEED, MAX_SPEED);
  drive(leftSpeed, rightSpeed);
  previousError = error;
}

void printDebug() {
  if (millis() - lastDebugMs < 200) return;
  lastDebugMs = millis();
  Serial.print(F("ADC L/C/R="));
  Serial.print(sensorRaw[0]); Serial.print('/');
  Serial.print(sensorRaw[1]); Serial.print('/');
  Serial.println(sensorRaw[2]);
}

void setup() {
  Serial.begin(115200);
  pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT); pinMode(PWMA, OUTPUT);
  pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT); pinMode(PWMB, OUTPUT);
  pinMode(STBY, OUTPUT);
  digitalWrite(STBY, HIGH);
  for (uint8_t pin : SENSOR_PINS) pinMode(pin, INPUT);
  stopMotors();
  Serial.println(F("MC-MazeBot ready. Lift wheels and check motor direction first."));
  delay(1000);
}

void loop() {
  readSensors();
  printDebug();

  if (!seesAnyLine()) {
    // Search gently in the direction of the last known line position.
    const int search = previousError < 0 ? -55 : 55;
    drive(search, -search);
    return;
  }

  if (isJunction() && millis() - lastJunctionMs > JUNCTION_LOCKOUT_MS) {
    stopMotors();
    delay(35); // settle before taking the branch reading
    chooseBranch();
    return;
  }

  followLine();
}
