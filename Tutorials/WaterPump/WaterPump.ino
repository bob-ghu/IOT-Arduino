#define RELAY_PIN 3  // Relay control pin

void setup() {
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);  // Make sure pump is off at start
  Serial.begin(9600);
}

void loop() {
  // Turn the pump ON
  Serial.println("Pump ON");
  digitalWrite(RELAY_PIN, HIGH);  // Activates relay (depends on relay logic)
  delay(10000); // Pump runs for 5 seconds

  // Turn the pump OFF
  Serial.println("Pump OFF");
  digitalWrite(RELAY_PIN, LOW);
  delay(5000); // Wait 5 seconds before turning it on again
}