#include <ESP32Servo.h>

Servo baseServo;
Servo jointServo;

int basePin = 32;
int jointPin = 35;

void setup() {
  Serial.begin(115200);

  baseServo.attach(basePin, 400, 2600);
  jointServo.attach(jointPin, 500, 2400);

  Serial.println("Q → Base 0 → 220");
  Serial.println("q → Joint 0 → 220");
  Serial.println("Y → Base 220 → 0");
  Serial.println("y → Joint 220 → 0");
}

void loop() {

  if (Serial.available()) {
    char key = Serial.read();

    // -------- BASE: 0 → 220 --------
    if (key == 'Q') {
      Serial.println("BASE: 0 → 220");

      for (int i = 20; i <= 75; i += 2) {
        baseServo.write(i);
        Serial.print("Base Angle: ");
        Serial.println(i);
        delay(200);
      }
    }

    // -------- JOINT: 0 → 220 --------
    if (key == 'q') {
      Serial.println("JOINT: 0 → 220");

      for (int i = 0; i <= 220; i += 2) {
        jointServo.write(i);
        Serial.print("Joint Angle: ");
        Serial.println(i);
        delay(200);
      }
    }

    // -------- BASE: 220 → 0 --------
    if (key == 'Y') {
      Serial.println("BASE: 220 → 0");

      for (int i = 75; i >= 20; i -= 2) {
        baseServo.write(i);
        Serial.print("Base Angle: ");
        Serial.println(i);
        delay(200);
      }
    }

    // -------- JOINT: 220 → 0 --------
    if (key == 'y') {
      Serial.println("JOINT: 220 → 0");

      for (int i = 220; i >= 0; i -= 2) {
        jointServo.write(i);
        Serial.print("Joint Angle: ");
        Serial.println(i);
        delay(200);
      }
    }
  }
}