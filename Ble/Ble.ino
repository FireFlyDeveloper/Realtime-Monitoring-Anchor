#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

BLEScan* pBLEScan;

HardwareSerial BridgeSerial(2);

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {

    int rssi = advertisedDevice.getRSSI();
    if (rssi < -95) return;

    String mac = advertisedDevice.getAddress().toString();
    mac.toUpperCase();

    unsigned long ts = millis();

    BridgeSerial.print(mac);
    BridgeSerial.print(",");
    BridgeSerial.print(rssi);
    BridgeSerial.print(",");
    BridgeSerial.println(ts);
  }
};

void setup() {
  Serial.begin(115200);

  BridgeSerial.begin(115200, SERIAL_8N1, 16, 17);

  BLEDevice::init("");
  pBLEScan = BLEDevice::getScan();

  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks(), true);
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(50);
  pBLEScan->setWindow(50);
  pBLEScan->setDuplicateFilter(false);

  pBLEScan->start(0, nullptr, false);
}

void loop() {}
