#include <Servo.h>
#include <Stepper.h>

// Define output pins
const int WATER_PUMP = 2;
const int BUZZER_LIGHT = 3;
const int SERVO_MOTOR = 11;
Servo servoGate;

// Define input pins
const int ULTRASONIC_TRIGGER = 13;
const int ULTRASONIC_ECHO = 12;
const int PHOTORESISTOR = A0;
const int WATER_LEVEL_SENSOR = A1;

// Toggles for system modes
bool artifactProtection = true;
bool nightSecurity = true;
bool floodProtection = true;

// Sensor thresholds
int distanceThreshold = 10;
int lightLevelThreshold = 20;
int waterLevelThreshold = 500;

// Timing for sensor readings
unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 500; // Read sensors every 500 ms

// States for system actuators
bool buzzerState = false;
int servoAngle = 90;
bool buzzerOn = false;
bool pumpOn = false;

void setup() {
  Serial.begin(9600);

  // Set pin modes
  pinMode(BUZZER_LIGHT, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);
  pinMode(ULTRASONIC_TRIGGER, OUTPUT);
  pinMode(WATER_PUMP, OUTPUT);

  // Attach and initialize servo to starting angle
  servoGate.attach(SERVO_MOTOR);
  servoGate.write(servoAngle);
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorRead >= sensorInterval) {
    lastSensorRead = now;

    // Reset to default states
    servoAngle = 90; // Default to open gate
    pumpOn = false;
    buzzerOn = false;

    // --- Ultrasonic Distance Sensor Reading ---
    digitalWrite(ULTRASONIC_TRIGGER, LOW);
    delayMicroseconds(2);
    digitalWrite(ULTRASONIC_TRIGGER, HIGH);
    delayMicroseconds(10);
    digitalWrite(ULTRASONIC_TRIGGER, LOW);
    long duration = pulseIn(ULTRASONIC_ECHO, HIGH); // Measure the time until echo is received
    int distance = duration * 0.034 / 2; // Convert echo time to distance in cm

    // --- Read Light and Water Sensors ---
    int lightLevel = analogRead(PHOTORESISTOR);
    int waterLevel = analogRead(WATER_LEVEL_SENSOR);

    // Send sensor data in CSV format: distance, lightLevel, waterLevel
    Serial.print(distance);
    Serial.print(",");
    Serial.print(lightLevel);
    Serial.print(",");
    Serial.print(waterLevel);
    Serial.print("\n");

    // --- Artifact Protection Logic ---
    if (artifactProtection) {
      if (distance <= distanceThreshold) {
        servoAngle = 180;
        buzzerOn = true;
      }
    }

    // --- Night Security Logic ---
    if (nightSecurity) {
      if (lightLevel <= lightLevelThreshold) {
        servoAngle = 180;
      }
    }

    // --- Flood Protection Logic ---
    if (floodProtection) {
      if (waterLevel >= waterLevelThreshold) {
        pumpOn = true;
        servoAngle = 180;
        buzzerOn = true;
      }
    }

    // --- Buzzer Alarm Logic ---
    if (buzzerOn) {
      if (buzzerState) {
        buzzerState = false;
        buzzerOn = true;
      } 
      else {
        buzzerState = true;
        buzzerOn = false;
      }
    }

    digitalWrite(BUZZER_LIGHT, buzzerOn ? HIGH : LOW); // Apply buzzer state
    servoGate.write(servoAngle); // Move servo to target angle
  }

  // --- Listen for commands from Raspberry Pi ---
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    if (command == "SERVO_CLOSE") {
      servoAngle = 90;
    } else if (command == "SERVO_OPEN") {
      servoAngle = 180;
    } else if (command == "BUZZ_LIGHT") {
      buzzerOn = true;
    } else if (command == "BUZZ_STOP") {
      buzzerOn = false;
    } else if (command == "ARTIFACT_ON") {
      artifactProtection = true;
    } else if (command == "ARTIFACT_OFF") {
      artifactProtection = true;
    } else if (command == "NIGHT_ON") {
      nightSecurity = true;
    } else if (command == "NIGHT_OFF") {
      nightSecurity = false;
    } else {}
  }
}