#include <SPI.h>
#include <MFRC522.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

#define SS_PIN 10
#define RST_PIN 9

#define RED_PIN 6
#define GREEN_PIN 5
#define BLUE_PIN 3

MFRC522 rfid(SS_PIN, RST_PIN);
LiquidCrystal_I2C lcd(0x27,  16, 2);

void setup() {
  Serial.begin(9600);
  SPI.begin();
  rfid.PCD_Init();
  Serial.println("Scan RFID card...");
    
  //initialize lcd screen
  lcd.init();
  // turn on the backlight
  lcd.backlight();
  pinMode(RED_PIN,  OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
}

void loop() {
  setColor(255, 255, 255); // Red Color
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  lcd.clear();
  delay(200);
  setColor(255, 0, 0); // Red Color
  // tell the screen to write on the top row
  lcd.setCursor(0,0);
  lcd.print("LINE 1: TEST TEST TEST");
  lcd.setCursor(0,1);
  // tell the screen to write “hello, from” on the top  row
  lcd.print("LINE 2: TEST TEST TEST");
  // tell the screen to write on the bottom  row

  Serial.print("UID: ");

  for (byte i = 0; i < rfid.uid.size; i++) {
  if (rfid.uid.uidByte[i] < 0x10) {
    Serial.print("0");
  }

  Serial.print(rfid.uid.uidByte[i], HEX);
  Serial.print(" ");
}

  Serial.println();

  rfid.PICC_HaltA();
}

void setColor(int redValue, int greenValue,  int blueValue) {
  analogWrite(RED_PIN, redValue);
  analogWrite(GREEN_PIN,  greenValue);
  analogWrite(BLUE_PIN, blueValue);
}