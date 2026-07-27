#include <ESP32Servo.h>

// -------- SERVOS --------
Servo baseServo;
Servo jointServo;
Servo gripperServo;
Servo rotateServo;   // ✅ NEW

int servoPinBase    = 25;
int servoPinJoint   = 26;
int servoPinGripper = 33;
int servoPinRotate  = 32;   // ✅ NEW (D32)

// -------- ULTRASONIC --------
#define TRIG_PIN 13
#define ECHO_PIN 12

const int BASE_OFFSET = 45;

// -------- STATES --------
bool autoMode = false;
bool gripped = false;
bool lifting = false;
bool sorting = false;
bool returning = false;

int currentJointAngle = 90;
int currentBaseAngle = 150;
int currentRotateAngle = 90;   // ✅ NEW

int stableCount = 0;
const int requiredStable = 3;

// -------- GRIPPER --------
int GRIP_OPEN  = 20;
int GRIP_CLOSE_MAX = 85;

// -------- POSITIONS --------
int RIGHT_BIN = 0;
int CENTER_POS = 150;
int CENTER_ROTATE = 90;   // ✅ NEW
int DROP_JOINT = 45;      

// -------- KEY CONTROL --------
int getAngleFromKey(char key) {
  switch (key) {
    case 'Q': case 'q': return 0;
    case 'W': case 'w': return 30;
    case 'E': case 'e': return 45;
    case 'R': case 'r': return 60;
    case 'T': case 't': return 90;
    case 'Y': case 'y': return 120;
    case 'U': case 'u': return 135;
    default: return -1;
  }
}

// -------- ULTRASONIC --------
float getDistance() {
  float total = 0;

  for (int i = 0; i < 3; i++) {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);
    float distance = duration * 0.034 / 2.0;

    total += distance;
    delay(50);
  }

  return total / 3.0;
}

// -------- SMART GRIP --------
void smartGrip() {
  Serial.println("Closing gripper...");

  for (int angle = GRIP_OPEN; angle <= GRIP_CLOSE_MAX; angle += 3) {
    gripperServo.write(angle);
    delay(120);
  }

  Serial.println("Grip done");
}

// -------- SETUP --------
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  baseServo.setPeriodHertz(50);
  jointServo.setPeriodHertz(50);
  gripperServo.setPeriodHertz(50);
  rotateServo.setPeriodHertz(50);   // ✅ NEW

  baseServo.attach(servoPinBase, 500, 2400);
  jointServo.attach(servoPinJoint, 500, 2400);
  gripperServo.attach(servoPinGripper, 500, 2400);
  rotateServo.attach(servoPinRotate, 500, 2400); // ✅ NEW

  jointServo.write(currentJointAngle);
  baseServo.write(currentBaseAngle);
  gripperServo.write(GRIP_OPEN);
  rotateServo.write(CENTER_ROTATE); // ✅ NEW

  Serial.println("Manual: QWERTYU");
  Serial.println("A = Auto | M = Manual");
}

// -------- LOOP --------
void loop() {

  // -------- SERIAL CONTROL --------
  if (Serial.available()) {
    char key = Serial.read();

    if (key == 'A') {
      autoMode = true;
      gripped = false;
      lifting = false;
      sorting = false;
      returning = false;

      currentJointAngle = 90;
      currentBaseAngle = 150;
      currentRotateAngle = CENTER_ROTATE;

      jointServo.write(currentJointAngle);
      baseServo.write(currentBaseAngle);
      rotateServo.write(currentRotateAngle); // ✅ NEW

      Serial.println("AUTO MODE ENABLED");
      return;
    }

    if (key == 'M') {
      autoMode = false;
      Serial.println("MANUAL MODE ENABLED");
      return;
    }

    if (!autoMode) {
      int angle = getAngleFromKey(key);
      if (angle == -1) return;

      if (key >= 'A' && key <= 'Z') {
        int corrected = constrain(angle + BASE_OFFSET, 0, 180);
        baseServo.write(corrected);
      } else {
        currentJointAngle = angle;
        jointServo.write(currentJointAngle);
      }
    }
  }

  // -------- AUTO MODE --------
  if (autoMode) {

    float targetDistance = 6;
    float maxValidDistance = 40.0;

    if (!gripped) {
      gripperServo.write(GRIP_OPEN);
    }

    // -------- SEARCH / APPROACH --------
    if (!gripped) {

      float distance = getDistance();

      if ((distance == 0 || distance > maxValidDistance) && currentJointAngle > 0) {
        currentJointAngle -= 5;
        jointServo.write(currentJointAngle);
        delay(300);
      }

      else if (distance > targetDistance && currentJointAngle > 0) {
        currentJointAngle -= 5;
        jointServo.write(currentJointAngle);
        delay(300);
      }

      else if (distance > targetDistance && currentJointAngle == 0) {
        currentBaseAngle -= 5;
        baseServo.write(currentBaseAngle);
        delay(300);
      }

      else if (distance > 0 && distance <= targetDistance) {

        stableCount++;

        if (stableCount >= requiredStable) {
          smartGrip();
          gripped = true;
          lifting = true;
          stableCount = 0;
        }
      }
      else {
        stableCount = 0;
      }
    }

    // -------- LIFT --------
    if (lifting) {

      if (currentBaseAngle < CENTER_POS) {
        currentBaseAngle += 5;
        baseServo.write(currentBaseAngle);
        delay(200);
      }

      if (currentJointAngle < 90) {
        currentJointAngle += 5;
        jointServo.write(currentJointAngle);
        delay(200);
      }

      if (currentJointAngle >= 90 && currentBaseAngle >= CENTER_POS) {
        lifting = false;
        sorting = true;
      }
    }

    // -------- SORTING (USING ROTATE SERVO) --------
    if (sorting) {

      // Rotate 90 → 0
      if (currentRotateAngle > RIGHT_BIN) {
        currentRotateAngle -= 5;
        rotateServo.write(currentRotateAngle);
        delay(200);
      }

      // Lower joint only
      else if (currentJointAngle > DROP_JOINT) {
        currentJointAngle -= 5;
        jointServo.write(currentJointAngle);
        delay(200);
      }

      // Release
      else {
        gripperServo.write(GRIP_OPEN);
        delay(500);

        sorting = false;
        returning = true;
      }
    }

    // -------- RETURN --------
    if (returning) {

      if (currentJointAngle < 90) {
        currentJointAngle += 5;
        jointServo.write(currentJointAngle);
        delay(200);
      }

      // Rotate back 0 → 90
      else if (currentRotateAngle < CENTER_ROTATE) {
        currentRotateAngle += 5;
        rotateServo.write(currentRotateAngle);
        delay(200);
      }

      else {
        returning = false;
        gripped = false;
      }
    }
  }
}