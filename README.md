# ESP32 BLE RTLS Anchor (Dual-ESP32 Architecture)

Production-ready indoor **BLE-based Real-Time Location System (RTLS)** using:

* 🔵 ESP32 #1 → BLE Anchor (Scanner)
* 🟢 ESP32 #2 → WiFi + MQTT Bridge
* 📡 MQTT Broker → `Broker_server`
* 🔐 MQTT Auth → `IoT / Home_IoT`

Designed for scalable indoor inventory tracking.

---

## 🏗 Architecture

```
BLE Tags
   ↓
ESP32 (BLE Scanner Anchor)
   ↓ UART
ESP32 (WiFi Bridge)
   ↓ MQTT
Server / RTLS Engine
```

### Responsibilities

| Device     | Responsibility                                          |
| ---------- | ------------------------------------------------------- |
| BLE ESP32  | Continuous active scan, RSSI collection                 |
| WiFi ESP32 | Batch buffering, MQTT publishing, reconnection handling |
| Server     | Filtering, smoothing, trilateration, storage            |

---

## 📡 Features

* Continuous **Active BLE Scan**
* Duplicate filter disabled (high RSSI sampling)
* Batched MQTT publishing (200 ms interval)
* WiFi auto-reconnect
* MQTT auto-reconnect
* Anchor ID tagging
* Production-safe architecture (BLE separated from WiFi)

---

## 🔵 ESP32 #1 – BLE Anchor

### Function

* Performs continuous active BLE scanning
* Sends `MAC,RSSI,timestamp` via UART

### Scan Settings

| Parameter        | Value    |
| ---------------- | -------- |
| Scan Type        | Active   |
| Interval         | 50 ms    |
| Window           | 50 ms    |
| Duplicate Filter | Disabled |

### UART Output Format

```
MAC,RSSI,timestamp
```

Example:

```
F4:E5:76:A0:AA:4D,-63,15432
```

---

## 🟢 ESP32 #2 – WiFi MQTT Bridge

### Function

* Receives UART readings
* Batches data every 200 ms
* Publishes to MQTT
* Handles reconnection automatically

### MQTT Configuration

```
Broker: broker_url
Port:   1883
User:   broker_user
Pass:   broker_password
Topic:  rtls/readings
```

### MQTT Payload Example

```json
[
  {
    "anchor_id": "A1",
    "mac": "F4:E5:76:A0:AA:4D",
    "rssi": -63,
    "timestamp": 15432
  }
]
```

---

## ⚙ Installation

### Requirements

* Arduino IDE or PlatformIO
* ESP32 Board Package
* Libraries:

  * `PubSubClient`
  * `WiFi`
  * `BLE` (for BLE anchor)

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

* Auto reconnect if disconnected

### MQTT

* Automatic retry every 2 seconds
* Client ID = Anchor ID

---

## ⚡ Why Batching?

Batching every **200 ms**:

* Reduces network overhead
* Prevents MQTT flooding
* Keeps latency low (~5 updates/sec)
* Improves stability

For inventory RTLS, 200 ms delay is negligible.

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

To add anchors:

1. Change:

```
#define ANCHOR_ID "A2"
```

2. Deploy in new location.
3. Server will automatically differentiate anchors by `anchor_id`.

---

## 👨‍💻 Author

Indoor RTLS system built for scalable inventory tracking using ESP32.
