#define WATER_SENSOR_PIN A0  // Connect sensor's analog output to A0

void setup() {
  Serial.begin(9600);
}

void loop() {
  int waterLevel = analogRead(WATER_SENSOR_PIN);

  Serial.print("Water Level Value: ");
  Serial.println(waterLevel);  // Range: 0 (dry) to 1023 (fully submerged)

  delay(500);
}