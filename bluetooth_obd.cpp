#include "bluetooth_obd.h"
#include "globals.h"
#include "pins.h"
#include "system.h"

#define BT_DISCOVER_TIME 5000

String ByteArraytoString(esp_bd_addr_t bt_address) {
  String txt = "";
  String nib = "";
  for (int i = 0; i < ESP_BD_ADDR_LEN + 1; i++) {
    nib = String(bt_address[i], HEX);
    if (nib.length() < 2)
      nib = "0" + nib;
    txt = txt + nib + ":";
  }
  nib = String(bt_address[ESP_BD_ADDR_LEN + 1], HEX);
  if (nib.length() < 2) nib = "0" + nib;
  txt = txt + nib;
  return txt;
}

void scanBTdevice() {
  digitalWrite(LED_BLUE_PIN, LOW);
#ifdef SERIAL_DEBUG
  Serial.println("Discovering bluetooth client...");
#endif
  Terminal("Scanning for OBDII Adaptor...", 0, 48, 320, 191);

  btDeviceCount = 0;
  if (BTSerial.discoverAsync([](BTAdvertisedDevice* pDevice) {
    String txt = pDevice->toString().c_str();
#ifdef SERIAL_DEBUG
    Serial.printf("Found a new device: %s\n", pDevice->toString().c_str());
#endif
    deviceName[btDeviceCount] = pDevice->getName().c_str();
    deviceAddr[btDeviceCount] = pDevice->getAddress().toString().c_str();
    btDeviceCount++;
  })) {
    delay(BT_DISCOVER_TIME);
    BTSerial.discoverAsyncStop();
#ifdef SERIAL_DEBUG
    Serial.println("Discovering stopped");
#endif
    digitalWrite(LED_BLUE_PIN, HIGH);
    delay(1000);
  } else {
#ifdef SERIAL_DEBUG
    Serial.println("Error on discovering bluetooth clients.");
#endif
  }

  String txt = "Found " + String(btDeviceCount) + " device(s)";
  Terminal(txt, 0, 48, 320, 191);

  for (int i = 0; i < btDeviceCount; i++) {
    txt = String(i + 1) + ". " + deviceName[i] + " - " + deviceAddr[i];
    Terminal(txt, 0, 48, 320, 191);
    delay(100);

    if (deviceName[i] == client_name) {
      foundOBD2 = true;
      String str = deviceAddr[i];
      int StringCount = 0;
      while (str.length() > 0) {
        int index = str.indexOf(':');
        if (index == -1) {
          client_addr[StringCount] = strtol(str.c_str(), 0, 16);
          str = "";
        } else {
          client_addr[StringCount] = strtol(str.substring(0, index).c_str(), 0, 16);
          StringCount++;
          str = str.substring(index + 1);
        }
      }
    } else {
      foundOBD2 = false;
    }
  }

  if (foundOBD2) {
    txt = "Connecting to " + client_name + " - " + ByteArraytoString(client_addr);
    Terminal(txt, 0, 48, 320, 191);
#ifdef SERIAL_DEBUG
    Serial.println(txt);
#endif
    BTSerial.connect(client_addr, 0, sec_mask, role);
    prompt = true;
    delay(1000);
    digitalWrite(LED_GREEN_PIN, LOW);
  } else {
    Terminal("OBDII Adaptor not found!", 0, 48, 320, 191);
#ifdef SERIAL_DEBUG
    Serial.println("OBD2 not found");
#endif
  }
}
