#ifndef METER_DISPLAY_H
#define METER_DISPLAY_H

#include <Arduino.h>

// Meter drawing functions
void numericMeter(int cell, byte pid);
void plotNumeric(int cell, float data, int warn, bool digit);
void arcMeter(int cell, byte pid);
void plotArc(int cell, String label, float data, int warn, int min, int max, bool digit);
void vBarMeter(int cell, byte pid);
void plotVBar(int cell, float data, int warn, int min, int max, bool digit);

// Screen initialisation
void initScreen();

// Access to module-local PID arrays (used by main loop)
String*  getMeterPidList();
uint8_t* getMeterPidReadSkip();
uint8_t* getMeterPidCurrentSkip();

// State helpers
void engine_off_count_reset();
void resetOldData(int i);

// OBD data processing
void getAB(String str);
void engine_onoff(int data, byte pid);
void updateMeter(uint8_t pidNo, String response);

#endif
