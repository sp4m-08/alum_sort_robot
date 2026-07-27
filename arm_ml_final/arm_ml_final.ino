#include <ESP32Servo.h>

// -------- SERVOS --------
Servo baseServo;
Servo jointServo;
Servo gripperServo;
Servo rotateServo;

int servoPinBase    = 2;
int servoPinJoint   = 4;
int servoPinGripper = 19;
int servoPinRotate  = 18;

// -------- ULTRASONIC --------
#define TRIG_PIN 16
#define ECHO_PIN 17

// -------- STATES --------
bool autoMode = false;
bool gripped = false;
bool lifting = false;
bool sorting = false;
bool returning = false;

// -------- ML SIGNAL --------
char mlSignal = 'X';   // 'A' = aluminium, 'N' = non-aluminium

// -------- ANGLES --------
int currentJointAngle = 90;
int currentBaseAngle = 150;
int currentRotateAngle = 90;

int stableCount = 0;
const int requiredStable = 3;

// -------- GRIPPER --------
int GRIP_OPEN  = 20;
int GRIP_CLOSE_MAX = 90;

// -------- POSITIONS --------
int RIGHT_BIN = 0;     // Aluminium
int LEFT_BIN  = 180;   // Non-Aluminium
int CENTER_POS = 150;
int CENTER_ROTATE = 90;
int DROP_JOINT = 30;

// -------- TIMING --------
unsigned long lastStepTime = 0;
const int STEP_DELAY = 40;

// -------- ULTRASONIC --------
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  return duration * 0.034 / 2.0;
}

// -------- SMART GRIP --------
void smartGrip() {
  for (int angle = GRIP_OPEN; angle <= GRIP_CLOSE_MAX; angle += 3) {
    gripperServo.write(angle);
    delay(60);
  }
}

// -------- SETUP --------
void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  baseServo.attach(servoPinBase, 500, 2400);
  jointServo.attach(servoPinJoint, 500, 2400);
  gripperServo.attach(servoPinGripper, 500, 2400);
  rotateServo.attach(servoPinRotate, 500, 2400);

  jointServo.write(currentJointAngle);
  baseServo.write(currentBaseAngle);
  rotateServo.write(currentRotateAngle);
  gripperServo.write(GRIP_OPEN);

  Serial.println("A = Auto | M = Manual");
}

// -------- LOOP --------
void loop() {

  // -------- SERIAL INPUT --------
  if (Serial.available()) {
    char key = Serial.read();

    // AUTO MODE
    if (key == 'A') {
      autoMode = true;

      gripped = false;
      lifting = false;
      sorting = false;
      returning = false;

      currentJointAngle = 90;
      currentBaseAngle = CENTER_POS;
      currentRotateAngle = CENTER_ROTATE;

      jointServo.write(currentJointAngle);
      baseServo.write(currentBaseAngle);
      rotateServo.write(currentRotateAngle);
    }

    // MANUAL MODE
    if (key == 'M') {
      autoMode = false;
    }

    // -------- ML SIGNAL --------
    if (key == 'A' || key == 'N') {
      mlSignal = key;
      Serial.print("ML Signal: ");
      Serial.println(mlSignal);
    }
  }

  if (!autoMode) return;

  // -------- NON-BLOCKING --------
  if (millis() - lastStepTime < STEP_DELAY) return;
  lastStepTime = millis();

  float distance = getDistance();

  // -------- SEARCH --------
  if (!gripped) {

    gripperServo.write(GRIP_OPEN);

    if ((distance == 0 || distance > 40) && currentJointAngle > 0) {
      currentJointAngle -= 2;
      jointServo.write(currentJointAngle);
    }

    else if (distance > 6 && currentJointAngle > 0) {
      currentJointAngle -= 2;
      jointServo.write(currentJointAngle);
    }

    else if (distance > 6 && currentJointAngle == 0) {
      currentBaseAngle -= 2;
      baseServo.write(currentBaseAngle);
    }

    else if (distance > 0 && distance <= 6) {
      stableCount++;

      if (stableCount >= requiredStable) {
        smartGrip();
        gripped = true;
        lifting = true;
        stableCount = 0;
      }
    } else {
      stableCount = 0;
    }
  }

  // -------- LIFT --------
  else if (lifting) {

    bool done = true;

    if (currentJointAngle < 90) {
      currentJointAngle += 2;
      jointServo.write(currentJointAngle);
      done = false;
    }

    if (currentBaseAngle < CENTER_POS) {
      currentBaseAngle += 2;
      baseServo.write(currentBaseAngle);
      done = false;
    }

    if (done) {
      lifting = false;
      sorting = true;
    }
  }

  // -------- SORTING --------
  else if (sorting) {

    bool done = true;

    // 🔥 Decide direction from ML
    int targetRotate = CENTER_ROTATE;

    if (mlSignal == 'A') {
      targetRotate = RIGHT_BIN;   // Aluminium → right
    }
    else if (mlSignal == 'N') {
      targetRotate = LEFT_BIN;    // Non-Aluminium → left
    }

    // rotate base
    if (currentRotateAngle > targetRotate) {
      currentRotateAngle -= 2;
      rotateServo.write(currentRotateAngle);
      done = false;
    }
    else if (currentRotateAngle < targetRotate) {
      currentRotateAngle += 2;
      rotateServo.write(currentRotateAngle);
      done = false;
    }

    // lower arm
    else if (currentJointAngle > DROP_JOINT) {
      currentJointAngle -= 2;
      jointServo.write(currentJointAngle);
      done = false;
    }

    if (done) {
      gripperServo.write(GRIP_OPEN);
      sorting = false;
      returning = true;
    }
  }

  // -------- RETURN --------
  else if (returning) {

    bool done = true;

    if (currentJointAngle < 90) {
      currentJointAngle += 2;
      jointServo.write(currentJointAngle);
      done = false;
    }

    else if (currentRotateAngle < CENTER_ROTATE) {
      currentRotateAngle += 2;
      rotateServo.write(currentRotateAngle);
      done = false;
    }

    if (done) {
      returning = false;
      gripped = false;
      mlSignal = 'X';   // reset after cycle
    }
  }
}