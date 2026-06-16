#include <AccelStepper.h>

AccelStepper StepperLeft(AccelStepper::FULL4WIRE, 6, 8, 7, 9);
AccelStepper StepperRight(AccelStepper::FULL4WIRE, 10, 12, 11, 13);

void setup() {
  StepperLeft.setMaxSpeed(4000);
  StepperLeft.setAcceleration(400);
  StepperRight.setMaxSpeed(4000);
  StepperRight.setAcceleration(400);
  Serial.begin(9600);
}

void loop() {
  Serial.println("moving");
  StepperLeft.setSpeed(-4000);
  StepperLeft.runSpeed();
  StepperRight.setSpeed(4000);
  StepperRight.runSpeed();
}