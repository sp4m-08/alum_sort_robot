#include <ESP32Servo.h>

// -------- SERVOS --------
Servo baseServo;
Servo jointServo;
Servo gripperServo;
Servo rotateServo;

int servoPinBase    = 2;
int servoPinJoint   = 4;
int servoPinGripper = 19;
int servoPinRotate  = 5;

// -------- ULTRASONIC --------
#define TRIG_PIN 22
#define ECHO_PIN 23

// -------- DEBUG --------
bool debug = true;
unsigned long lastPrintTime = 0;

void logMsg(String msg) {
  if (debug) Serial.println(msg);
}

// -------- STATES --------
bool autoMode = false;
bool gripped = false;
bool lifting = false;
bool sorting = false;
bool returning = false;

int currentJointAngle = 90;
int currentBaseAngle = 150;
int currentRotateAngle = 90;

int stableCount = 0;
const int requiredStable = 3;

// -------- GRIPPER --------
int GRIP_OPEN  = 20;
int GRIP_CLOSE_MAX = 90;

// -------- POSITIONS --------
int RIGHT_BIN = 0;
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
  float dist = duration * 0.034 / 2.0;

  // Print every 300ms
  if (debug && millis() - lastPrintTime > 300) {
    Serial.print("📏 Distance: ");
    Serial.print(dist);
    Serial.println(" cm");
    lastPrintTime = millis();
  }

  return dist;
}

// -------- SMART GRIP --------
void smartGrip() {
  logMsg("🤏 Gripping object...");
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

  logMsg("🚀 System Ready");
  logMsg("A = Auto Mode | M = Manual Mode");
}

// -------- LOOP --------
void loop() {

  // SERIAL CONTROL
  if (Serial.available()) {
    char key = Serial.read();

    if (key == 'A') {
      logMsg("🔄 Switching to AUTO mode");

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
      rotateServo.write(currentRotateAngle);
    }

    if (key == 'M') {
      logMsg("🛑 Switching to MANUAL mode");
      autoMode = false;
    }
  }

  if (!autoMode) return;

  // NON-BLOCKING STEP CONTROL
  if (millis() - lastStepTime < STEP_DELAY) return;
  lastStepTime = millis();

  float distance = getDistance();

  // -------- SEARCH --------
  if (!gripped) {

    logMsg("🔍 Searching...");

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
        logMsg("📦 Object detected - gripping");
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

    logMsg("⬆️ Lifting object...");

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
      logMsg("✅ Lift complete");
      lifting = false;
      sorting = true;
    }
  }

  // -------- SORTING --------
  else if (sorting) {

    logMsg("➡️ Moving to RIGHT BIN");

    bool done = true;

    if (currentRotateAngle > RIGHT_BIN) {
      currentRotateAngle -= 2;
      rotateServo.write(currentRotateAngle);
      done = false;
    }

    else if (currentJointAngle > DROP_JOINT) {
      currentJointAngle -= 2;
      jointServo.write(currentJointAngle);
      done = false;
    }

    if (done) {
      logMsg("📤 Dropping object");
      gripperServo.write(GRIP_OPEN);
      sorting = false;
      returning = true;
    }
  }

  // -------- RETURN --------
  else if (returning) {

    logMsg("🔙 Returning to center");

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
      logMsg("🎯 Cycle complete\n");
      returning = false;
      gripped = false;
    }
  }
}