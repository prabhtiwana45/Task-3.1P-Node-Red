#include <WiFiNINA.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <BH1750.h>

// ===== Wi-Fi =====
#define WIFI_SSID      "PRABHNOOR 1237"
#define WIFI_PASSWORD  "99b,26F0"

// ===== MQTT (HiveMQ Cloud) =====
#define MQTT_SERVER    "a2ab3bc7aaa64667b49882b3215a39dd.s1.eu.hivemq.cloud"
#define MQTT_PORT      8883
#define MQTT_USER      "Prabhtiwana88"
#define MQTT_PASSWORD  "Prabhover@12"

#define TOPIC_STATUS   "sensor/light"
#define TOPIC_VALUE    "sensor/light_lux"

// BH1750 object
BH1750 lightMeter;

bool inSunlight = false;

// Lux thresholds (adjust after testing)
float ON_THRESHOLD  = 600.0;   // lux = sunlight detected
float OFF_THRESHOLD = 400.0;   // lux = sunlight stopped

WiFiSSLClient wifiSSLClient;      // TLS client (port 8883)
PubSubClient mqttClient(wifiSSLClient);

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.println("Connecting to WiFi...");
  }
  Serial.print("WiFi OK. IP: ");
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  while (!mqttClient.connected()) {
    Serial.print("Connecting MQTT...");
    if (mqttClient.connect("Nano33IoT", MQTT_USER, MQTT_PASSWORD)) {
      Serial.println("connected.");
    } else {
      Serial.print("failed rc=");
      Serial.print(mqttClient.state());
      Serial.println(" retrying in 5s");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Try to start BH1750 at both possible addresses
  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23, &Wire)) {
    Serial.println("BH1750 found at 0x23");
  } else if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x5C, &Wire)) {
    Serial.println("BH1750 found at 0x5C");
  } else {
    Serial.println("BH1750 not found! Check wiring.");
  }

  connectWiFi();
  connectMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  if (!mqttClient.connected()) connectMQTT();
  mqttClient.loop();

  float lux = lightMeter.readLightLevel(); // read lux from BH1750
  Serial.print("Light: ");
  Serial.print(lux);
  Serial.println(" lx");

  // Publish lux value
  char buf[16];
  snprintf(buf, sizeof(buf), "%.2f", lux);  // works on SAMD
  mqttClient.publish(TOPIC_VALUE, buf);

  // State machine with hysteresis
  if (!inSunlight && lux >= ON_THRESHOLD) {
    inSunlight = true;
    mqttClient.publish(TOPIC_STATUS, "Sunlight detected");
    Serial.println("-> Sunlight detected");
  } else if (inSunlight && lux <= OFF_THRESHOLD) {
    inSunlight = false;
    mqttClient.publish(TOPIC_STATUS, "No sunlight");
    Serial.println("-> No sunlight");
  }

  delay(5000); // every 5s
}
