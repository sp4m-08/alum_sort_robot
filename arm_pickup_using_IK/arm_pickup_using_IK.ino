#include <ESP32Servo.h>

Servo baseServo;
Servo jointServo;

#define BASE_PIN 13
#define JOINT_PIN 14

#define TRIG_PIN 26
#define ECHO_PIN 25

// Arm geometry (cm)
const float L1 = 9.0;
const float L2 = 9.5;

// Ultrasonic height from table when arm is raised
const float SENSOR_HEIGHT = 11.0;

int baseAngle = 45;
int jointAngle = 90;

enum RobotState
{
  HOME,
  SCAN,
  APPROACH,
  LOWER,
  GRIP,
  LIFT,
  DONE
};

RobotState state = HOME;

float objectDistance = 0;

// ---------------- ULTRASONIC ----------------

float getDistance()
{
  float total = 0;

  for(int i=0;i<5;i++)
  {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);

    float d = duration * 0.034 / 2;

    total += d;

    delay(30);
  }

  return total / 5.0;
}
// ---------------- SMOOTH SERVO ----------------

void smoothMove(Servo &servo, int &current, int target)
{
  if(abs(target - current) < 2) return;   // ignore tiny movements

  if (current < target)
  {
    for (int i = current; i <= target; i++)
    {
      servo.write(i);
      delay(15);
    }
  }
  else
  {
    for (int i = current; i >= target; i--)
    {
      servo.write(i);
      delay(15);
    }
  }

  current = target;
}

// ---------------- INVERSE KINEMATICS ----------------

void moveArmIK(float distance)
{
  float y = SENSOR_HEIGHT - distance;

  if (y < 1) y = 1;

  // Assume object lies roughly 10 cm in front of base
  float x = 10;

  float d = sqrt(x*x + y*y);

  // Prevent unreachable targets
  if(d > (L1 + L2))
  {
    Serial.println("Target unreachable");
    return;
  }

  float cosTheta2 = (d*d - L1*L1 - L2*L2) / (2 * L1 * L2);
  cosTheta2 = constrain(cosTheta2, -1, 1);

  float theta2 = acos(cosTheta2);

  float theta1 = atan2(y, x) - atan2(L2*sin(theta2), L1 + L2*cos(theta2));

  int targetBase  = theta1 * 180 / PI;
  int targetJoint = theta2 * 180 / PI;

  targetBase  = constrain(targetBase, 20, 160);
  targetJoint = constrain(targetJoint, 20, 160);

  Serial.print("IK Base: ");
  Serial.println(targetBase);

  Serial.print("IK Joint: ");
  Serial.println(targetJoint);

  smoothMove(baseServo, baseAngle, targetBase);
  smoothMove(jointServo, jointAngle, targetJoint);
}
// ---------------- SETUP ----------------

void setup()
{
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  baseServo.setPeriodHertz(50);
  jointServo.setPeriodHertz(50);

  baseServo.attach(BASE_PIN, 500, 2400);
  jointServo.attach(JOINT_PIN, 500, 2400);

  baseServo.write(baseAngle);
  jointServo.write(jointAngle);

  Serial.println("Robot Ready");

  Serial.println("Manual Test Controls:");
Serial.println("H = HOME");
Serial.println("S = SCAN");
Serial.println("A = APPROACH");
Serial.println("L = LOWER");
Serial.println("G = GRIP");
Serial.println("U = LIFT");
Serial.println("D = DONE");
}

void manualControl()
{
  if (Serial.available())
  {
    char cmd = Serial.read();

    switch(cmd)
    {
      case 'h':
      case 'H':
        state = HOME;
        break;

      case 's':
      case 'S':
        state = SCAN;
        break;

      case 'a':
      case 'A':
        state = APPROACH;
        break;

      case 'l':
      case 'L':
        state = LOWER;
        break;

      case 'g':
      case 'G':
        state = GRIP;
        break;

      case 'u':
      case 'U':
        state = LIFT;
        break;

      case 'd':
      case 'D':
        state = DONE;
        break;
    }
  }
}

// ---------------- MAIN LOOP ----------------

void loop()
{
  manualControl();

  switch(state)
  {

    // ---------------- HOME ----------------

    case HOME:

      Serial.println("STATE: HOME");

      smoothMove(baseServo, baseAngle, 90);
      smoothMove(jointServo, jointAngle, 90);

      delay(1000);

      //state = SCAN;

      break;

    // ---------------- SCAN ----------------

    case SCAN:

      Serial.println("STATE: SCAN");

      objectDistance = getDistance();

      Serial.print("Distance: ");
      Serial.println(objectDistance);

      if(objectDistance > 0 && objectDistance < 12)
      {
        //state = APPROACH;
      }

      delay(800);

      break;

    // ---------------- APPROACH ----------------

    case APPROACH:

      Serial.println("STATE: APPROACH");

      moveArmIK(objectDistance);

      delay(800);

      //state = LOWER;

      break;

    // ---------------- LOWER ----------------

    case LOWER:

      Serial.println("STATE: LOWER");

      smoothMove(jointServo, jointAngle, jointAngle + 10);

      delay(500);

      //state = GRIP;

      break;

    // ---------------- GRIP ----------------

    case GRIP:

      Serial.println("STATE: GRIP OBJECT");

      // Future: close gripper servo

      delay(1000);

      //state = LIFT;

      break;

    // ---------------- LIFT ----------------

    case LIFT:

      Serial.println("STATE: LIFT");

      smoothMove(jointServo, jointAngle, 90);

      delay(800);

      //state = DONE;

      break;

    // ---------------- DONE ----------------

    case DONE:

      Serial.println("STATE: DONE");

      // Future: rotate base and drop in sorting bin

      delay(2000);

      //state = HOME;

      break;

  }

}