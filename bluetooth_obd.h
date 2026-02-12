#ifndef BLUETOOTH_OBD_H
#define BLUETOOTH_OBD_H

#include <Arduino.h>

String ByteArraytoString(esp_bd_addr_t bt_address);
void scanBTdevice();

#endif
