# ESP32 BLE iBeacon RTLS Anchor (Dual-ESP32 Architecture)

Production-ready indoor **BLE iBeacon-based Real-Time Location System (RTLS)** using:

* 🔵 ESP32 #1 → BLE Anchor (iBeacon Scanner)
* 🟢 ESP32 #2 → WiFi + MQTT Bridge
* 📡 MQTT Broker → Configurable broker
* 🔐 MQTT Auth → `username / password`

Designed for scalable indoor inventory tracking using iBeacon technology.

---

## 🏗 Architecture

```
iBeacon Tags
   ↓
ESP32 (BLE Scanner Anchor) ← UART → ESP32 (WiFi Bridge)
                                                  ↓ MQTT
                                           Server / RTLS Engine
```

### Responsibilities

| Device     | Responsibility                                          |
| ---------- | ------------------------------------------------------- |
| BLE ESP32  | Continuous active iBeacon scan, UUID/Major/Minor parsing |
| WiFi ESP32 | UART parsing, MQTT publishing, WiFi/MQTT reconnection  |
| Server     | Filtering, smoothing, trilateration, storage          |

---

## 📡 Features

* Continuous **Active BLE iBeacon Scan**
* iBeacon UUID, Major, Minor, TXPower extraction
* RSSI filtering (drops signals below -95 dBm)
* Individual MQTT message publishing (not batched)
* WiFi auto-reconnect with 5-second retry delay
* MQTT auto-reconnect with 5-second retry delay
* Anchor ID tagging
* Heartbeat messages every 60 seconds
* Production-safe architecture (BLE separated from WiFi)

---

## 🔵 ESP32 #1 – BLE Anchor (iBeacon Scanner)

### Function

* Performs continuous active BLE scanning for iBeacons
* Parses iBeacon data: UUID, Major, Minor, TXPower, RSSI
* Sends data via UART in CSV format

### Scan Settings

| Parameter        | Value    |
| ---------------- | -------- |
| Scan Type        | Active   |
| Interval         | 100 ms   |
| Window           | 99 ms    |
| Duplicate Filter | Disabled |
| RSSI Threshold   | -95 dBm  |

### UART Output Format

```
MAC,RSSI,Timestamp,Major,Minor,TXPower,UUID
```

Example:

```
F4:E5:76:A0:AA:4D,-63,15432,1,100,-59,12345678-1234-1234-1234-123456789ABC
```

---

## 🟢 ESP32 #2 – WiFi MQTT Bridge

### Function

* Receives UART readings from BLE Anchor
* Parses CSV beacon data
* Publishes individual messages to MQTT (not batched)
* Handles WiFi and MQTT reconnection automatically
* Sends heartbeat every 60 seconds

### MQTT Configuration

```
Broker: MQTT_SERVER (configurable)
Port:   1883
User:   USERNAME
Pass:   USER_PASSWORD
Topic:  rtls/readings
QoS:    1 (At least once delivery)
```

### MQTT Payload Example

```json
{
  "anchor_id": "A4",
  "mac": "F4:E5:76:A0:AA:4D",
  "rssi": -63,
  "timestamp": 15432,
  "major": 1,
  "minor": 100,
  "tx_power": -59,
  "uuid": "12345678-1234-1234-1234-123456789ABC",
  "uptime": 123456,
  "wifi_rssi": -45
}
```

### Status Topic

Status messages are published to `rtls/status`:

```json
{
  "anchor_id": "A4",
  "status": "online",
  "timestamp": 123456,
  "ip": "192.168.1.100"
}
```

---

## ⚙ Installation

### Requirements

* Arduino IDE or PlatformIO
* ESP32 Board Package
* Libraries (install via Arduino Library Manager):

  * `PubSubClient` - MQTT client
  * `ArduinoJson` - JSON serialization
  * `BLE` (included with ESP32 board package)

### Configuration

Before uploading, edit the following in `Wifi/Wifi.ino`:

```cpp
#define MQTT_SERVER   "your_mqtt_broker_ip"
#define MQTT_PORT     1883
#define MQTT_USER     "your_username"
#define MQTT_PASS     "your_password"
#define ANCHOR_ID     "A1"  // Unique ID for this anchor
```

And configure WiFi credentials:

```cpp
const char* WIFI_SSID = "Your_WiFi_SSID";
const char* WIFI_PASSWORD = "Your_WiFi_Password";
```

---

## 🧩 Hardware Wiring

### UART Connection

| BLE ESP32 | WiFi ESP32 |
| --------- | ---------- |
| TX2       | RX2        |
| GND       | GND        |

Default pins:

```
TX2 = GPIO17
RX2 = GPIO16
```

---

## 🔁 Reconnection Strategy

### WiFi

* Auto reconnect on disconnect
* Retry interval: 5 seconds
* Maximum 20 connection attempts on initial connect

### MQTT

* Automatic retry every 5 seconds if disconnected
* Client ID = `ANCHOR_ID` + `_` + MAC address
* QoS 1 (at least once delivery)

### Heartbeat

* Publishes status to `rtls/status` topic every 60 seconds
* Includes anchor_id, status, timestamp, and IP address

---

## ⚡ Why Individual Messages?

This system publishes **individual MQTT messages** for each beacon reading rather than batching:

* Real-time delivery - each reading is published immediately
* Simpler server-side processing - no need to parse batches
* Lower latency for time-sensitive applications
* MQTT QoS 1 ensures at least once delivery

For RTLS applications where each sample matters, individual message publishing provides better visibility into the data flow.

---

## 📊 Expected Performance

With:

* 100–200 ms tag advertising interval
* Active scan
* 6 dBi antenna

You can expect:

* 8–15 RSSI samples/sec per tag
* Room-level accuracy
* 3–5 meter positioning (RSSI-based)

---

## 🚀 Scaling to Multiple Anchors

To add more anchors:

1. Change the `ANCHOR_ID` in `Wifi/Wifi.ino`:

```cpp
#define ANCHOR_ID "A1"  // or "A2", "A3", etc.
```

2. Change the directory/file name in `Ble/Ble.ino` if you want different CSV headers (optional)

3. Deploy in new locations.

The server will automatically differentiate anchors by `anchor_id` field in the MQTT payload.

---

## 👨‍💻 Author

Indoor RTLS system built for scalable inventory tracking using ESP32.
