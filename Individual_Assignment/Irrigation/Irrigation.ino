// Define digital output pins
const int BUZZER_LIGHT = 2;
const int WATER_PUMP = 3;

// Define analog input pins
const int WATER_LEVEL = A0;
const int SOIL_MOISTURE = A1;
const int PHOTORESISTOR = A2;

unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 500; // Read sensors every 500 ms

void setup() {
  Serial.begin(9600); // Initialize serial communication with Raspberry Pi at 9600 baud
  
  // Set output pins
  pinMode(BUZZER_LIGHT, OUTPUT);
  pinMode(WATER_PUMP, OUTPUT);
  
  // Set input pins
  pinMode(WATER_LEVEL, INPUT);
  pinMode(SOIL_MOISTURE, INPUT);
  pinMode(PHOTORESISTOR, INPUT);
}

void loop() {
  unsigned long now = millis();

  if (now - lastSensorRead >= sensorInterval) {
    lastSensorRead = now;
    // --- Read sensor values and send them to Raspberry Pi ---
    int waterLevel = analogRead(WATER_LEVEL);
    int soilMoisture = map(analogRead(SOIL_MOISTURE), 0, 1023, 255, 0); // Map the 10-bit data to 8-bit data
    int lightLevel = analogRead(PHOTORESISTOR);

    // Send sensor data in CSV format: waterLevel,soilMoisture,lightLevel
    Serial.print(waterLevel);
    Serial.print(",");
    Serial.print(soilMoisture);
    Serial.print(",");
    Serial.print(lightLevel);
    Serial.print("\n");
  }

  // --- Listen for commands from Raspberry Pi ---
  if (Serial.available() > 0) {
    char command = Serial.read();
    switch (command) {
      case '1': // Turn ON water pump
        digitalWrite(WATER_PUMP, HIGH);
        break;
      case '2': // Turn OFF water pump
        digitalWrite(WATER_PUMP, LOW);
        break;
      case '3': // Turn ON buzzer & light
        digitalWrite(BUZZER_LIGHT, HIGH);
        break;
      case '4': // Turn OFF buzzer & light
        digitalWrite(BUZZER_LIGHT, LOW);
        break;
      default: // Ignore unrecognized commands
        break;
    }
  }
}