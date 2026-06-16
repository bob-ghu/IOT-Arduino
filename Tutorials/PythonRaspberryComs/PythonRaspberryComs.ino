void setup() {
  Serial.begin(9600);
  pinMode(2, OUTPUT);
  pinMode(3, OUTPUT);
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == '1') {
      digitalWrite(2, HIGH);  // turn on pin 2
    }
    if (command == '2') {
      digitalWrite(2, LOW);   // turn off pin 2
    }
    if (command == '3') {
      digitalWrite(3, HIGH);  // turn on pin 3
    }
    if (command == '4') {
      digitalWrite(3, LOW);   // turn off pin 3
    }
  }
}