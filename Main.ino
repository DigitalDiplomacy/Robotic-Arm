#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <AccelStepper.h>

// Constants for servo PWM range
#define SERVO_MIN 150
#define SERVO_MAX 600

// Servo channels
#define SHOULDER_CH 0
#define ELBOW_CH    1
#define GRIPPER_CH  2

// Current positions for each servo
float shoulderPos = 90;
float elbowPos = 90;
float gripperPos = 90;

// Function declaration
void moveServoSmooth(int channel, float &currentAngle, float targetAngle, int delayTime = 20);

// Stepper setup (28BYJ-48: IN1, IN3, IN2, IN4)
AccelStepper stepper(AccelStepper::HALF4WIRE, 8, 10, 9, 11);
Adafruit_PWMServoDriver pwm = Adafruit_PWMServoDriver();

void setup() {
  Serial.begin(9600);
  Serial.println("System Initializing...");

  pwm.begin();
  pwm.setPWMFreq(50); // Standard servo frequency

  stepper.setMaxSpeed(500.0);
  stepper.setAcceleration(200.0);

  // Initialize all servos to neutral positions
  moveServoSmooth(SHOULDER_CH, shoulderPos, 90);
  moveServoSmooth(ELBOW_CH, elbowPos, 90);
  moveServoSmooth(GRIPPER_CH, gripperPos, 90);

  Serial.println("Setup complete.\nStarting pick and place routine...");
  delay(1000);
}

// Smooth and slow servo movement
void moveServoSmooth(int channel, float &currentAngle, float targetAngle, int delayTime) {
  float step = (targetAngle > currentAngle) ? 0.5 : -0.5;
  while (abs(targetAngle - currentAngle) >= 0.5) {
    currentAngle += step;
    int pulse = map(currentAngle, 0, 180, SERVO_MIN, SERVO_MAX);
    pwm.setPWM(channel, 0, pulse);
    delay(delayTime);
  }
  // Final correction
  currentAngle = targetAngle;
  int finalPulse = map(currentAngle, 0, 180, SERVO_MIN, SERVO_MAX);
  pwm.setPWM(channel, 0, finalPulse);
}

void pickAndPlace() {
  Serial.println("Rotating base to object...");
  stepper.moveTo(200); // Adjust angle to pick position
  stepper.runToPosition();

  Serial.println("Lowering arm to pick...");
  moveServoSmooth(SHOULDER_CH, shoulderPos, 60);
  moveServoSmooth(ELBOW_CH, elbowPos, 120);

  Serial.println("Closing gripper...");
  moveServoSmooth(GRIPPER_CH, gripperPos, 30); // Close
  delay(500);

  Serial.println("Lifting object...");
  moveServoSmooth(ELBOW_CH, elbowPos, 40);
  moveServoSmooth(SHOULDER_CH, shoulderPos, 40);

  Serial.println("Rotating base to place location...");
  stepper.moveTo(-200); // Adjust for placement location
  stepper.runToPosition();

  Serial.println("Lowering arm to place...");
  moveServoSmooth(SHOULDER_CH, shoulderPos, 60);
  moveServoSmooth(ELBOW_CH, elbowPos, 120);

  Serial.println("Opening gripper...");
  moveServoSmooth(GRIPPER_CH, gripperPos, 100); // Open
  delay(500);

  Serial.println("Lifting back up...");
  moveServoSmooth(ELBOW_CH, elbowPos, 40);
  moveServoSmooth(SHOULDER_CH, shoulderPos, 40);

  Serial.println("Returning base to center...");
  stepper.moveTo(0);
  stepper.runToPosition();

  Serial.println("Cycle complete.\n");
  delay(2000);
}

void loop() {
  pickAndPlace();
}
