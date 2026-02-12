#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <Preferences.h>
#include <BluetoothSerial.h>
#include <TFT_eSPI.h>
#include "CST820.h"
#include "pins.h"
#include "pid_config.h"

// Internal temperature sensor (ESP32)
#ifdef __cplusplus
extern "C" {
#endif
  uint8_t temprature_sens_read();
#ifdef __cplusplus
}
#endif
uint8_t temprature_sens_read();

// Hardware objects
extern Preferences pref;
extern TFT_eSPI tft;
extern CST820 touch;
extern BluetoothSerial BTSerial;

// Display geometry (landscape 320x240)
extern const uint16_t screenWidth;
extern const uint16_t screenHeight;

// Sleep / thermal constants
constexpr uint32_t SLEEP_DURATION = 180UL * 1000000UL;  // 3 min in us
constexpr uint8_t  tempOverheat   = 55;

// Build info
extern const char compile_date[];

// ELM327 state
extern uint8_t initIndex;

// PID reading state
extern uint8_t layout;
extern uint8_t pidIndex;
extern bool    prompt;
extern bool    skip;
extern uint8_t A;
extern uint8_t B;
extern uint8_t pidRead;

// Timing
extern uint32_t updateTime;
extern long     runtime;
extern long     holdtime;

// Display / UI state
extern bool    dim;
extern uint8_t LIGHT_LEVEL;
extern bool    press;
extern bool    showsystem;
extern float   tempRead;
extern int8_t  tempOffset;

// Communication buffers
extern String bt_message;
extern String se_message;

// Bluetooth discovery
extern String        deviceName[8];
extern String        deviceAddr[8];
extern int           btDeviceCount;
extern esp_bd_addr_t client_addr;
extern String        client_name;
extern esp_spp_sec_t sec_mask;
extern esp_spp_role_t role;
extern bool          foundOBD2;

// Warning thresholds (mutable, saved to NVR)
extern String warningValue[7];

#endif
