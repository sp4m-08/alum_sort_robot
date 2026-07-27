#include <ESP32Servo.h>

Servo baseServo;
Servo jointServo;

// GPIO pins
int servoPinBase  = 25;  // Base rotation
int servoPinJoint = 26;  // First joint (shoulder/elbow)

void setup() {
  // Allocate all PWM timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // Set servo frequency
  baseServo.setPeriodHertz(50);
  jointServo.setPeriodHertz(50);

  // Attach servos (MG90S pulse range)
  baseServo.attach(servoPinBase, 500, 2400);
  jointServo.attach(servoPinJoint, 500, 2400);
}

void loop() {

  // Move both servos forward
  for (int pos = 90; pos <= 170; pos++) {
    baseServo.write(pos);        // Base rotates
    jointServo.write(pos /10);   // Joint moves slower (mechanically safer)
    delay(10);
  }

  // Move both servos backward
  for (int pos = 170; pos >= 90; pos--) {
    baseServo.write(pos);
    jointServo.write(pos /5);
    delay(10);
  }
}
