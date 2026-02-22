#include <WiFi.h>
#include <PubSubClient.h>

#define MQTT_SERVER   "MQTT_SERVER"
#define MQTT_PORT     1883
#define MQTT_USER     "USER"
#define MQTT_PASS     "PASSWORD"
#define MQTT_TOPIC    "rtls/readings"

#define BATCH_INTERVAL 200
#define WIFI_RETRY_DELAY 2000
#define MQTT_RETRY_DELAY 2000

// Set your unique anchor ID
#define ANCHOR_ID "A4"

HardwareSerial AnchorSerial(2);
WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long lastBatchTime = 0;
String batchJson = "[";

void setup() {
  Serial.begin(115200);
  AnchorSerial.begin(115200, SERIAL_8N1, 16, 17);

  connectWiFi();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  connectMQTT();
}

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin("SSID", "PASSWORD");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(WIFI_RETRY_DELAY);
  }
  Serial.println("\nWiFi connected");
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.println("Connecting to MQTT...");
    if (mqttClient.connect(ANCHOR_ID, MQTT_USER, MQTT_PASS)) {
      Serial.println("MQTT connected");
    } else {
      Serial.print("MQTT failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(", retrying...");
      delay(MQTT_RETRY_DELAY);
    }
  }
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost, reconnecting...");
    connectWiFi();
  }

  if (!mqttClient.connected()) {
    Serial.println("MQTT lost, reconnecting...");
    connectMQTT();
  }

  mqttClient.loop();

  while (AnchorSerial.available()) {
    String line = AnchorSerial.readStringUntil('\n');
    line.trim();
    int firstComma = line.indexOf(',');
    int secondComma = line.indexOf(',', firstComma + 1);
    if (firstComma == -1 || secondComma == -1) continue;

    String mac = line.substring(0, firstComma);
    String rssi = line.substring(firstComma + 1, secondComma);
    String ts = line.substring(secondComma + 1);

    batchJson += "{\"anchor_id\":\"" + String(ANCHOR_ID) + "\",\"mac\":\"" + mac + "\",\"rssi\":" + rssi + ",\"timestamp\":" + ts + "},";
  }

  unsigned long now = millis();
  if (now - lastBatchTime >= BATCH_INTERVAL && batchJson.length() > 1) {
    batchJson.remove(batchJson.length() - 1);
    batchJson += "]"; 

    if (mqttClient.connected()) {
      mqttClient.publish(MQTT_TOPIC, batchJson.c_str());
    } else {
      Serial.println("MQTT disconnected, batch not sent");
    }

    batchJson = "[";
    lastBatchTime = now;
  }
}
