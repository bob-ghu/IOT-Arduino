#include <AccelStepper.h>

const int stepsPerRevolution = 1200;

AccelStepper myStepper(AccelStepper::FULL4WIRE, 8, 10, 9, 11);

void setup() {
  // set the speed at 60 rpm:
  myStepper.setMaxSpeed(1000);
  myStepper.setAcceleration(200);
  // initialize the serial port:
  Serial.begin(9600);
}

void loop() {
  // step one revolution  in one direction:
  Serial.println("clockwise");
  SteppermyStepperLeft.move(stepsPerRevolution);  // Move 200 steps CW
  while (myStepper.distanceToGo() != 0) {
    myStepper.run();
  }
  delay(500);

  // step one revolution in the other direction:
  Serial.println("counterclockwise");
  myStepper.move(-stepsPerRevolution);  // Move 200 steps counter CW
  while (myStepper.distanceToGo() != 0) {
    myStepper.run();
  }
  delay(500);
}

