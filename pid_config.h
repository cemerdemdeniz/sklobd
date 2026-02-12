#ifndef PID_CONFIG_H
#define PID_CONFIG_H

#include <Arduino.h>

#define array_length(x) (sizeof(x) / sizeof(x[0]))

// PID count and layout count (compile-time constants)
constexpr uint8_t maxpidIndex = 7;
constexpr uint8_t max_layout = 5;

// ELM327 initialisation commands
extern const String elm327Init[8];
extern const uint8_t elm327InitCount;

// PID configuration table
// Columns: Label, Unit, PID, Formula, Min, Max, Skip, Digit, DefaultWarn
extern const String pidConfig[7][9];

// Layout -> cell -> pidIndex mapping
extern const byte pidInCell[5][7];

// Factory default temperature offset
extern const int8_t factoryTempOffset;

// Config menu lists
extern const String menuList[6];
extern const String parameterList[8][2];
extern const int pidWarnStep[8];

#endif
