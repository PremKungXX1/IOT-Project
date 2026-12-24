#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22
const int GREEN_LED = 19;
DHT dht(DHTPIN, DHTTYPE);

const char *ssid = "Wokwi-GUEST";
const char *password = "";
WiFiClient wifiClient;

const char *mqttServer = "broker.hivemq.com";
const int mqttPort = 1883;
const char *mqttUser = "";
const char *mqttPassword = "";
const char *topic_pub_temp = "itkps/test101/temp";
const char *topic_pub_humid = "itkps/test101/humid";
PubSubClient mqttClient(wifiClient);

String publishMessage;
unsigned long delayInterval = 5000;
unsigned long previousMillis = 0;
float humidity = 0;
float temperature = 0;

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

void setup()
{
  Serial.begin(115200);
  pinMode(GREEN_LED, OUTPUT);
  dht.begin();
  setup_wifi();
  mqttClient.setServer(mqttServer, mqttPort);
}

void loop()
{
  if (!mqttClient.connected())
  {
    reconnectMQTT();
  }
  mqttClient.loop();

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= delayInterval)
  {
    previousMillis = currentMillis;

    digitalWrite(GREEN_LED, HIGH);
    humidity = dht.readHumidity();
    temperature = dht.readTemperature();
    delay(500);
    digitalWrite(GREEN_LED, LOW);

    if (isnan(humidity) || isnan(temperature))
    {
      Serial.println("Failed to read!");
      return;
    }

    publishMessage = String(temperature);
    bool tempSent = mqttClient.publish(topic_pub_temp, publishMessage.c_str());

    publishMessage = String(humidity);
    bool humidSent = mqttClient.publish(topic_pub_humid, publishMessage.c_str());

    if (tempSent && humidSent)
    {
      Serial.println("Publish Message Success!");
    }
    else
    {
      Serial.println("Publish Message Failed!");
    }
  }
}
