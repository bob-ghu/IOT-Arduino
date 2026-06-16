void setup() {
    Serial.begin(9600);
}

void loop() {
    int value = analogRead(A2);

    Serial.println("Analog  Value: ");
    Serial.println(value);
    
    delay(250);
}