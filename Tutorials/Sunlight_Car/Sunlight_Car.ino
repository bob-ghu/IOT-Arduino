#include <Stepper.h> // Include the AccelStepper library for stepper motor control

const int stepsPerRevolution = 200;

// Define two stepper motors using FULL4WIRE mode and specify motor pin sequences
Stepper StepperLeft(stepsPerRevolution, 6, 8, 7, 9);
Stepper StepperRight(stepsPerRevolution, 10, 12, 11, 13);

// Define pins for sensors
const int ULTRASONIC_TRIGGER = 4;
const int ULTRASONIC_ECHO = 5;
const int PHOTORESISTOR = A2;

// Threshold values for triggering actions
int distanceThreshold = 10;
int lightThreshold = 60;

unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 500; // Read sensors every 500 ms

void setup() {
  Serial.begin(9600);
  // Set pin modes for sensors
  pinMode(PHOTORESISTOR, INPUT);
  pinMode(ULTRASONIC_TRIGGER, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);

  // Set speed and acceleration parameters for stepper motors
  StepperLeft.setSpeed(100);
  StepperRight.setSpeed(100);
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorRead >= sensorInterval) {
    lastSensorRead = now;

    int lightLevel = analogRead(PHOTORESISTOR);

    // --- Measure distance using ultrasonic sensor ---
    digitalWrite(ULTRASONIC_TRIGGER, LOW); // Clear the trigger pin
    delayMicroseconds(2);
    digitalWrite(ULTRASONIC_TRIGGER, HIGH); // Send 10us pulse to trigger
    delayMicroseconds(10);
    digitalWrite(ULTRASONIC_TRIGGER, LOW);

    // Measure the time until echo is received
    int echoTime = pulseIn(ULTRASONIC_ECHO, HIGH);
    // Convert echo time to distance in cm
    int obstacleDistance = echoTime * 0.0343 / 2;

    Serial.print(lightLevel);
    Serial.print(",");
    Serial.println(obstacleDistance);

    // --- Control logic based on light and obstacle detection ---
    if (lightLevel < lightThreshold) { // If it's dark
      if (obstacleDistance <= distanceThreshold) {
        // If obstacle is close, spin in place counter-clockwise to avoid it
        StepperLeft.step(stepsPerRevolution);
        StepperRight.step(stepsPerRevolution);
      } else {
        // If path is clear, move both wheels forward to avoid it
        StepperLeft.step(-stepsPerRevolution);
        StepperRight.step(stepsPerRevolution);
      }
    }
  }
}