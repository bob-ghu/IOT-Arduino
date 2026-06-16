int buzzer = 3;

void setup() {
  pinMode(buzzer, OUTPUT);
}

void loop() {
  // nice short beep
  tone(buzzer, 1000);   // 1 kHz tone
  delay(200);
  noTone(buzzer);

  delay(800);
}