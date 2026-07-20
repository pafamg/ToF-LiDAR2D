#ifndef SERVO_CONTROLLER_H
#define SERVO_CONTROLLER_H

#include <ESP32Servo.h>

void servo_setup();
void servo_update();
float get_angle();
void set_angle(float newAngle);
void set_step(float step);

#endif