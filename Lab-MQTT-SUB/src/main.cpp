#include <Arduino.h>
#include <PubSubClient.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <ESP32Servo.h>

const int LCD_COLS = 16;
const int LCD_ROWS = 2;
LiquidCrystal_I2C lcd(0x27, LCD_COLS, LCD_ROWS);

const int SERVO_PIN = 14;
const int RELAY_PIN = 19;
Servo servo;

const char *ssid = "Wokwi-GUEST";
const char *password = "";
WiFiClient wifiClient;

const char *mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char *mqttUser = "";
const char *mqttPassword = "";
const char *topic_sub_temp = "itkps/test101/temp";
const char *topic_sub_humid = "itkps/test101/humid";
PubSubClient mqttClient(wifiClient);

float humidity = 0;
float temperature = 0;

void initLCD()
{
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Starting...!");
  delay(1000);
}

void displayLCD(int col, int row, String msg, bool clear = true)
{
  if (clear) lcd.clear();
  lcd.setCursor(col, row);
  lcd.print(msg);
}

int pos = 0;
int direction = 1;
unsigned long lastFan = 0;

void fanSpinning()
{
  if (millis() - lastFan >= 10)
  {
    lastFan = millis();
    pos += direction;
    servo.write(pos);
    if (pos >= 180 || pos <= 0) direction = -direction;
  }
}

void setup_wifi()
{
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("WiFi connected on ");
  Serial.print("IP address: ");
  Serial.print(WiFi.localIP());
  Serial.print(" MAC address: ");
  Serial.println(WiFi.macAddress());
}

void reconnectMQTT()
{
  char mqttinfo[80];
  char clientId[100] = "\0";
  snprintf(mqttinfo, 75, "Attempting MQTT connection at %s:%d (%s/%s)...",
           mqttServer, mqttPort, mqttUser, mqttPassword);
  while (!mqttClient.connected())
  {
    Serial.println(mqttinfo);
    sprintf(clientId, "ESP32Client-%04X", random(0xffff));
    if (mqttClient.connect(clientId))
    {
      Serial.println("---> MQTT Broker connected...");
      mqttClient.subscribe(topic_sub_temp);
      mqttClient.subscribe(topic_sub_humid);
    }
    else
    {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void mqttCallback(char *topic, byte *payload, unsigned int length)
{
  char payloadMsg[128];
  if (length > 127) length = 127;
  Serial.print("---> Message arrived in topic: ");
  Serial.println(topic);
  Serial.print("     Message:");
  for (unsigned int i = 0; i < length; i++)
  {
    Serial.print((char)payload[i]);
    payloadMsg[i] = (char)payload[i];
  }
  payloadMsg[length] = '\0';
  Serial.println();
  Serial.println("-----------------------");

  if (String(topic) == topic_sub_temp)
  {
    temperature = String(payloadMsg).toFloat();
    displayLCD(0, 0, "temp: " + String(temperature) + "   ", false);
  }
  else if (String(topic) == topic_sub_humid)
  {
    humidity = String(payloadMsg).toFloat();
    displayLCD(0, 1, "humid: " + String(humidity) + "   ", false);
  }
}

void setup()
{
  Serial.begin(115200);
  initLCD();
  servo.attach(SERVO_PIN);
  pinMode(RELAY_PIN, OUTPUT);
  setup_wifi();
  mqttClient.setServer(mqttServer, mqttPort);
  mqttClient.setCallback(mqttCallback);
}

void loop()
{
  if (!mqttClient.connected())
  {
    reconnectMQTT();
  }
  mqttClient.loop();

  if (temperature >= 33)
  {
    digitalWrite(RELAY_PIN, HIGH);
    fanSpinning();
  }
  else
  {
    digitalWrite(RELAY_PIN, LOW);
  }
}
