#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <BLEBeacon.h>

HardwareSerial BridgeSerial(2);  // UART2

// Define endian conversion macros if not already defined
#ifndef ENDIAN_CHANGE_U16
#define ENDIAN_CHANGE_U16(x) ((((x) & 0xFF00) >> 8) + (((x) & 0xFF) << 8))
#endif

BLEScan *pBLEScan;

// Safe print function with flow control
void safePrint(const String& data) {
  while (BridgeSerial.availableForWrite() < data.length()) {
    delay(1);  // Wait for buffer space
  }
  BridgeSerial.print(data);
}

void safePrintln(const String& data) {
  while (BridgeSerial.availableForWrite() < data.length() + 1) {
    delay(1);  // Wait for buffer space including newline
  }
  BridgeSerial.println(data);
}

class MyAdvertisedDeviceCallbacks : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice) {
    // Check for iBeacon manufacturer data
    if (advertisedDevice.haveManufacturerData() == true) {
      String strManufacturerData = advertisedDevice.getManufacturerData();
      
      // Buffer to store manufacturer data
      uint8_t cManufacturerData[255];
      size_t dataLength = strManufacturerData.length();
      
      // Bounds checking to prevent buffer overflow
      if (dataLength <= sizeof(cManufacturerData)) {
        memcpy(cManufacturerData, strManufacturerData.c_str(), dataLength);
        
        // Check if it's an iBeacon (Apple manufacturer ID 0x004C)
        if (dataLength == 25 && cManufacturerData[0] == 0x4C && cManufacturerData[1] == 0x00) {
          BLEBeacon oBeacon = BLEBeacon();
          oBeacon.setData(strManufacturerData);
          
          // Get the UUID from the beacon
          String beaconUUID = oBeacon.getProximityUUID().toString().c_str();
          beaconUUID.toUpperCase();
          
          int rssi = advertisedDevice.getRSSI();
          if (rssi < -95) return;  // Drop very weak noise
          
          String mac = advertisedDevice.getAddress().toString();
          mac.toUpperCase();
          
          unsigned long ts = millis();
          uint16_t major = ENDIAN_CHANGE_U16(oBeacon.getMajor());
          uint16_t minor = ENDIAN_CHANGE_U16(oBeacon.getMinor());
          int8_t txPower = oBeacon.getSignalPower();
          
          // Format: MAC,RSSI,timestamp,Major,Minor,TXPower,UUID
          String output = "";
          output += mac;
          output += ",";
          output += rssi;
          output += ",";
          output += ts;
          output += ",";
          output += major;
          output += ",";
          output += minor;
          output += ",";
          output += txPower;
          output += ",";
          output += beaconUUID;
          
          // Use safe print with flow control
          safePrintln(output);
        }
      }
    }
  }
};

void setup() {
  Serial.begin(115200);
  
  // UART2: TX=17, RX=16 (adjust pins as needed)
  BridgeSerial.begin(115200, SERIAL_8N1, 16, 17);
  
  // Increase UART buffer sizes for better flow control
  BridgeSerial.setTxBufferSize(1024);
  BridgeSerial.setRxBufferSize(1024);
  
  // Output CSV header with safe print
  safePrintln("MAC,RSSI,Timestamp,Major,Minor,TXPower,UUID");
  safePrintln("START,SCANNER,INITIALIZED");
  
  BLEDevice::init("");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks(), true);
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
  pBLEScan->setDuplicateFilter(false);
  
  // Start continuous scanning
  pBLEScan->start(0, nullptr, false);
}

void loop() {
  delay(1000);
}
