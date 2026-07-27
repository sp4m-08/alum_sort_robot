#include <ESP32Servo.h>

Servo baseServo;
Servo jointServo;

int servoPinBase  = 13;
int servoPinJoint = 14;

// Base servo offset
const int BASE_OFFSET = 45;

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  baseServo.setPeriodHertz(50);
  jointServo.setPeriodHertz(50);

  baseServo.attach(servoPinBase, 500, 2400);
  jointServo.attach(servoPinJoint, 500, 2400);

  Serial.println("Controls:");
  Serial.println("Base  : Q W E R T Y U");
  Serial.println("Joint : q w e r t y u");
}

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

void loop() {
  if (Serial.available()) {
    char key = Serial.read();
    int angle = getAngleFromKey(key);

    if (angle == -1) {
      Serial.println("Invalid key!");
      return;
    }
    
    if (key >= 'A' && key <= 'Z') {
      int corrected = angle + BASE_OFFSET;
      corrected = constrain(corrected, 0, 180);

      baseServo.write(corrected);
      Serial.println("Base → " + String(angle) + "°");
    }
    
    else {
      jointServo.write(angle);
      Serial.println("Joint → " + String(angle) + "°");
    }
  }
}
