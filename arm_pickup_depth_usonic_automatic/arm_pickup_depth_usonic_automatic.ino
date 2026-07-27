#include <ESP32Servo.h>

// -------- SERVOS --------
Servo baseServo;
Servo jointServo;
Servo gripperServo;

int servoPinBase    = 2;
int servoPinJoint   = 4;
int servoPinGripper = 19;   // ✅ NEW

#define TRIG_PIN 16
#define ECHO_PIN 17

const int BASE_OFFSET = 45;

// -------- STATES --------
bool autoMode = false;
bool gripped = false;
bool lifting = false;

int currentJointAngle = 0;
int currentBaseAngle = 0;
int stableCount = 0;
const int requiredStable = 3;

// -------- GRIPPER --------
int GRIP_OPEN  = 20;
int GRIP_CLOSE = 75;

// -------- REVERSE FIX --------
int applyJoint(int angle) {
  return 180 - angle;   // 🔁 reverse direction
}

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
    delay(100);
  }

  return total / 3.0;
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

  baseServo.attach(servoPinBase, 500, 2400);
  jointServo.attach(servoPinJoint, 200, 2400);
  gripperServo.attach(servoPinGripper, 500, 2400);

  // Initial positions
  jointServo.write(applyJoint(90));
  gripperServo.write(GRIP_OPEN);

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

      currentJointAngle = 90;
      jointServo.write(currentJointAngle);
      currentBaseAngle = 150;
      baseServo.write(currentBaseAngle);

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
        int corrected = angle + BASE_OFFSET;
        corrected = constrain(corrected, 0, 180);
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
    


    // -------- APPROACH / SEARCH --------
    if (!gripped) {

      float distance = getDistance();
      Serial.print("Measured Distance: ");
      Serial.println(distance);
      Serial.print("Joint Angle: ");
      Serial.println(currentJointAngle);

      // NO OBJECT
      if ((distance == 0 || distance > maxValidDistance) && currentJointAngle > 0) {

        Serial.println("Searching... Lowering Arm");

        currentJointAngle -= 5;
        jointServo.write(currentJointAngle);
        delay(400);
      }

      // OBJECT FAR
      else if (distance > targetDistance && currentJointAngle > 0) {

        Serial.println("Approaching Object");

        currentJointAngle -= 5;
        jointServo.write(currentJointAngle);
        delay(400);
      }

       else if (distance > targetDistance && currentJointAngle == 0){
        Serial.println("Moving base to approach Object...");
        Serial.print("Base Angle: ");
        Serial.println(currentBaseAngle);

        currentBaseAngle-=5;
        baseServo.write(currentBaseAngle);
        delay(400);
       }

      // OBJECT CLOSE
      else if (distance > 0 && distance <= targetDistance) {

        stableCount++;

        if (stableCount >= requiredStable) {
          Serial.println("OBJECT DETECTED - GRIPPING");
          Serial.print("Joint Angle: ");
          Serial.println(currentJointAngle);

          gripperServo.write(GRIP_CLOSE);   // 🔒 close
          delay(500);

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
    // -------- LIFT --------
if (lifting) {

  int liftTargetAngle = 90;
  int liftBaseTargetAngle = 150;

  // Move base independently
  if (currentBaseAngle < liftBaseTargetAngle) {
    currentBaseAngle += 5;
    baseServo.write(currentBaseAngle);
    delay(200);
  }

  // Move joint independently
  if (currentJointAngle < liftTargetAngle) {
    currentJointAngle += 5;
    jointServo.write(currentJointAngle);
    delay(200);
  }

  if (currentJointAngle >= liftTargetAngle && currentBaseAngle >= liftBaseTargetAngle) {
    Serial.println("LIFT COMPLETE");

    Serial.println("Sorting the metal in respective bin!");

    delay(500);

    // 🔓 OPEN GRIPPER (RELEASE OBJECT)
    gripperServo.write(GRIP_OPEN);
    Serial.println("Object Released");

    delay(500);

    lifting = false;
    autoMode = false;
  }
}
  }
}