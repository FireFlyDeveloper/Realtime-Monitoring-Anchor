#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#define MQTT_SERVER   "MQTT_SERVER"
#define MQTT_PORT     1883
#define MQTT_USER     "USERNAME"
#define MQTT_PASS     "USER_PASSWORD"
#define MQTT_TOPIC    "rtls/readings"
#define MQTT_QOS      1        // At least once delivery
#define MQTT_RETAIN   0        // Don't retain (0 = false, 1 = true)

#define WIFI_RETRY_DELAY  5000
#define MQTT_RETRY_DELAY  5000
#define SERIAL_TIMEOUT    50   // ms timeout for serial reads

// Set your unique anchor ID
#define ANCHOR_ID "A4"

// Network configuration
const char* WIFI_SSID = "IoT";
const char* WIFI_PASSWORD = "Home_IoT";

HardwareSerial AnchorSerial(2);  // UART2: TX=17, RX=16
WiFiClient espClient;
PubSubClient mqttClient(espClient);

unsigned long lastReconnectAttempt = 0;
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 60000;  // 60 seconds

// Buffer for JSON serialization
StaticJsonDocument<256> jsonDoc;

void setup() {
  Serial.begin(115200);
  AnchorSerial.begin(115200, SERIAL_8N1, 16, 17);
  AnchorSerial.setTimeout(SERIAL_TIMEOUT);

  connectWiFi();
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  connectMQTT();
  
  Serial.println("Receiver initialized, sending individual messages...");
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  // Handle any incoming MQTT messages if needed
  Serial.print("Message arrived on topic: ");
  Serial.print(topic);
  Serial.print(" - ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    Serial.print(".");
    delay(WIFI_RETRY_DELAY / 10);
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nWiFi connection failed - will retry in loop");
  }
}

bool connectMQTT() {
  Serial.print("Connecting to MQTT...");
  
  // Generate unique client ID with MAC address
  String clientId = String(ANCHOR_ID) + "_" + WiFi.macAddress();
  clientId.replace(":", "");
  
  if (mqttClient.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
    Serial.println(" connected");
    
    // Subscribe to topics if needed
    // mqttClient.subscribe("rtls/commands", MQTT_QOS);
    
    // Send birth message
    publishStatus("online");
    return true;
  } else {
    Serial.print(" failed, rc=");
    Serial.print(mqttClient.state());
    Serial.println(" will retry");
    return false;
  }
}

void publishStatus(const char* status) {
  jsonDoc.clear();
  jsonDoc["anchor_id"] = ANCHOR_ID;
  jsonDoc["status"] = status;
  jsonDoc["timestamp"] = millis();
  jsonDoc["ip"] = WiFi.localIP().toString();
  
  char buffer[256];
  size_t len = serializeJson(jsonDoc, buffer);
  
  if (mqttClient.connected()) {
    // Cast to const uint8_t* to match PubSubClient's expected type
    mqttClient.publish("rtls/status", (const uint8_t*)buffer, len, MQTT_RETAIN);
  }
}

void publishReading(const String& mac, int rssi, unsigned long timestamp, 
                    uint16_t major, uint16_t minor, int8_t txPower, const String& uuid) {
  // Build JSON document
  jsonDoc.clear();
  jsonDoc["anchor_id"] = ANCHOR_ID;
  jsonDoc["mac"] = mac;
  jsonDoc["rssi"] = rssi;
  jsonDoc["timestamp"] = timestamp;
  jsonDoc["major"] = major;
  jsonDoc["minor"] = minor;
  jsonDoc["tx_power"] = txPower;
  jsonDoc["uuid"] = uuid;
  jsonDoc["uptime"] = millis();
  
  // Add WiFi signal strength
  jsonDoc["wifi_rssi"] = WiFi.RSSI();
  
  // Serialize to buffer
  char buffer[512];
  size_t len = serializeJson(jsonDoc, buffer);
  
  // Publish with QoS 1 (at least once) - cast to const uint8_t*
  if (mqttClient.connected()) {
    boolean published = mqttClient.publish(MQTT_TOPIC, (const uint8_t*)buffer, len, MQTT_RETAIN);
    if (published) {
      Serial.print("✓ Published: ");
      Serial.println(mac);
    } else {
      Serial.print("✗ Publish failed: ");
      Serial.println(mac);
    }
  } else {
    Serial.println("MQTT disconnected - message lost");
  }
}

void reconnectNetworks() {
  // Reconnect WiFi if needed
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi lost, reconnecting...");
    connectWiFi();
  }
  
  // Reconnect MQTT if needed
  if (!mqttClient.connected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt > MQTT_RETRY_DELAY) {
      lastReconnectAttempt = now;
      if (connectMQTT()) {
        lastReconnectAttempt = 0;
      }
    }
  }
}

void sendHeartbeat() {
  unsigned long now = millis();
  if (now - lastHeartbeat >= HEARTBEAT_INTERVAL) {
    publishStatus("online");
    lastHeartbeat = now;
    Serial.println("Heartbeat sent");
  }
}

bool parseBeaconLine(const String& line, String& mac, int& rssi, unsigned long& timestamp,
                     uint16_t& major, uint16_t& minor, int8_t& txPower, String& uuid) {
  // Format: MAC,RSSI,timestamp,Major,Minor,TXPower,UUID
  int fields[7] = {0};
  int fieldCount = 0;
  int lastPos = 0;
  
  // Find all comma positions
  for (int i = 0; i < line.length() && fieldCount < 7; i++) {
    if (line[i] == ',') {
      fields[fieldCount++] = i;
    }
  }
  
  // Need at least 6 commas (7 fields)
  if (fieldCount < 6) return false;
  
  // Extract fields
  mac = line.substring(0, fields[0]);
  rssi = line.substring(fields[0] + 1, fields[1]).toInt();
  timestamp = line.substring(fields[1] + 1, fields[2]).toInt();
  major = line.substring(fields[2] + 1, fields[3]).toInt();
  minor = line.substring(fields[3] + 1, fields[4]).toInt();
  txPower = line.substring(fields[4] + 1, fields[5]).toInt();
  uuid = line.substring(fields[5] + 1);
  
  return true;
}

void loop() {
  // Handle network reconnections
  reconnectNetworks();
  mqttClient.loop();
  
  // Send periodic heartbeat
  sendHeartbeat();
  
  // Read and process BLE anchor lines
  while (AnchorSerial.available()) {
    String line = AnchorSerial.readStringUntil('\n');
    line.trim();
    
    if (line.length() == 0) continue;
    
    // Skip CSV header lines
    if (line.startsWith("MAC,RSSI") || line.startsWith("START")) {
      Serial.println("Received header: " + line);
      continue;
    }
    
    // Parse beacon data
    String mac, uuid;
    int rssi;
    unsigned long timestamp;
    uint16_t major, minor;
    int8_t txPower;
    
    if (parseBeaconLine(line, mac, rssi, timestamp, major, minor, txPower, uuid)) {
      // Publish individual message
      publishReading(mac, rssi, timestamp, major, minor, txPower, uuid);
      
      // Optional: Add small delay to prevent overwhelming MQTT broker
      delay(5);
    } else {
      Serial.print("Parse error: ");
      Serial.println(line);
    }
  }
  
  // Small delay to prevent CPU hogging
  delay(1);
}
