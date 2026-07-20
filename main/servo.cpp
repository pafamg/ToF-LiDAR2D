#include "servo.h"

static const int servoPin = 4;
static Servo myServo;

static float angle = 0.0;
static float step = 1.0;
static unsigned long moveInterval = 50;

static const int minMicros = 150;
static const int maxMicros = 2600;
static const float maxAngle = 180.0;

static unsigned long lastMove = 0;

int angleToMicros(float deg) {
  if (deg < 0) deg = 0;
  if (deg > maxAngle) deg = maxAngle;
  return minMicros + (int)((deg / maxAngle) * (maxMicros - minMicros));
}

void servo_setup() {
  myServo.setPeriodHertz(100);
  myServo.attach(servoPin, minMicros, maxMicros);
  delay(1000);
  Serial.println("setup servo completato");
}

void servo_update() {
  if (millis() - lastMove >= moveInterval) {
    angle += step;
    if (angle > maxAngle) angle = maxAngle;

    int micros = angleToMicros(angle);
    myServo.writeMicroseconds(micros);
    lastMove = millis();
  }
}

float get_angle() {
  return angle;
}

void set_angle(float newAngle) {
  angle = constrain(newAngle, 0.0, maxAngle);
  myServo.writeMicroseconds(angleToMicros(angle));
}

void set_step(float newStep) {
  step = newStep;
}
