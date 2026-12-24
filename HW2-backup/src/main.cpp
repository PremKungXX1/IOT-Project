#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define DHTPIN 12
#define DHTTYPE DHT22
const int SERVO_PIN = 14;

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servo;

void initLCD() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");
  delay(2000);
}

void displayLCD(int col, int row, String msg, bool clear = true) {
  if (clear) lcd.clear();
  lcd.setCursor(col, row);
  lcd.print(msg);
}

void fanSpinning() {
  int pos;
  for ( pos = 0; pos <= 180; pos += 1 ) {
    servo.write(pos);
    delay(10);
  }
  for ( pos = 180; pos >= 0; pos -= 1 ) {
    servo.write(pos);
    delay(10);
  }
}

void setup() {
  initLCD();
  dht.begin();
  servo.attach(SERVO_PIN);
  pinMode(19, OUTPUT);
}

long delayInterval = 5000;
long previousMillis = 0;
float humidity = 0;
float temperature = 0;

void loop() {
  unsigned currentMillis = millis();

  if ( currentMillis - previousMillis > delayInterval ) {
    previousMillis = currentMillis;

    humidity = dht.readHumidity();
    temperature = dht.readTemperature();

    if (isnan(humidity) || isnan(temperature)) {
      displayLCD(0, 0, "Failed to read!");
      return;
    }

    displayLCD(0, 0, "temp: " + String(temperature), true);
    displayLCD(0, 1, "humid: " + String(humidity), false);
  }

  if ( temperature >= 33) {
    digitalWrite(19, HIGH);
    fanSpinning();
  } else {
    digitalWrite(19, LOW);
  }
}