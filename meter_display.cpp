#include "meter_display.h"
#include "globals.h"
#include "pins.h"
#include "pid_config.h"
#include "image_render.h"
#include "audio.h"

// Cell coordinate lookup tables
static const uint16_t cell1_x[9] = { 0, 0, 0, 80, 80, 80, 160, 160, 160 };
static const uint16_t cell1_y[9] = { 0, 80, 160, 0, 80, 160, 0, 80, 160 };
static const uint16_t cell2_x[4] = { 0, 80, 160, 240 };

// Module-local state
static bool    blinkCell[9]                = {false,false,false,false,false,false,false,false,false};
static String  pidList[maxpidIndex]        = {};
static uint8_t pidReadSkip[maxpidIndex]    = {};
static uint8_t pidCurrentSkip[maxpidIndex] = {};
static uint8_t engine_off_count            = 0;
static float   old_data[maxpidIndex]       = {};

// Provide access to module-local state from main loop
String*  getMeterPidList()        { return pidList; }
uint8_t* getMeterPidReadSkip()    { return pidReadSkip; }
uint8_t* getMeterPidCurrentSkip() { return pidCurrentSkip; }
void engine_off_count_reset()     { engine_off_count = 0; }
void resetOldData(int i)          { old_data[i] = 0.0; }

void numericMeter(int cell, byte pid) {
  int w = screenWidth / 2;
  int h = screenHeight / 3;
  int x = cell1_x[cell - 1];
  int y = cell1_y[cell - 1];
  String label = pidConfig[pid][0];
  tft.drawRect(x, y, w, screenHeight, TFT_GREY);
  tft.fillRect(x + 2, y + 2, w - 5, h - 5, TFT_BLACK);
  tft.fillRectVGradient(x + 2, y + 2, w - 5, h * 0.33, TFT_BLUE, 0x0011);
  tft.setTextColor(TFT_WHITE);
  tft.drawCentreString(label, x + w / 2, y + 2, 4);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawRightString("---", x + w - 5, y + (h * 0.25) + 11, 6);
}

void plotNumeric(int cell, float data, int warn, bool digit) {
  int compare = warn / data;
  if (compare == 0) {
    int w = screenWidth / 2 - 1;
    int h = screenHeight / 3 - 1;
    int x = cell1_x[cell - 1];
    int y = cell1_y[cell - 1];
    if (blinkCell[cell]) {
      String result = String(data, digit);
      switch (result.length()) {
        case 2: result = "    " + result; break;
        case 3: result = "   " + result; break;
        case 4: result = "  " + result; break;
      }
      old_data[pidIndex] = data;
      tft.setTextColor(TFT_RED, TFT_BLACK);
      tft.drawRightString(result.c_str(), x + w - 5, y + (h * 0.25) + 11, 6);
    } else {
      tft.fillRect(x + 2, y + 28, w - 5, 50, TFT_BLACK);
    }
    blinkCell[cell] = !blinkCell[cell];
  } else {
    if (data != old_data[pidIndex]) {
      int w = screenWidth / 2 - 1;
      int h = screenHeight / 3 - 1;
      int x = cell1_x[cell - 1];
      int y = cell1_y[cell - 1];
      String result = String(data, digit);
      switch (result.length()) {
        case 2: result = "    " + result; break;
        case 3: result = "   " + result; break;
        case 4: result = "  " + result; break;
      }
      tft.setTextColor(TFT_GREEN, TFT_BLACK);
      tft.drawRightString(result.c_str(), x + w - 5, y + (h * 0.25) + 11, 6);
      old_data[pidIndex] = data;
    }
  }
}

void arcMeter(int cell, byte pid) {
  int w = screenWidth / 2;
  int h = screenHeight / 3;
  int x = cell1_x[cell - 1];
  int y = cell1_y[cell - 1];
  String label = pidConfig[pid][0];
  String unit  = pidConfig[pid][1];
  int min = pidConfig[pid][4].toInt();
  int max = pidConfig[pid][5].toInt();
  tft.fillRect(x, y, w, h, TFT_GREY);
  tft.fillRect(x + 2, y + 2, 156, 76, TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.drawCentreString(String(min).c_str(), x + 16, y + 10, 2);
  tft.drawCentreString(String(max).c_str(), x + w - 16, y + 10, 2);
  tft.drawRightString(unit.c_str(), x + 150, y + 60, 2);
  tft.drawCentreString(label.c_str(), x + 80, y + 58, 2);
  tft.setTextColor(TFT_GREEN);
  tft.drawString("---", x + 10, y + 60, 2);
  for (int angle = 135; angle < 225; angle++) {
    tft.drawSmoothArc(x + 80, y + 90, 80, 60, 134, angle, TFT_GREEN, TFT_DARKGREY, false);
  }
  for (int angle = 224; angle > 135; angle--) {
    tft.drawSmoothArc(x + 80, y + 90, 80, 60, angle + 1, 226, TFT_WHITE, TFT_DARKGREY, false);
  }
}

void plotArc(int cell, String label, float data, int warn, int min, int max, bool digit) {
  if (data != old_data[pidIndex]) {
    int x = cell1_x[cell - 1];
    int y = cell1_y[cell - 1];
    String result = String(data, digit);
    switch (result.length()) {
      case 2: result = result + "   "; break;
      case 3: result = result + "  "; break;
      case 4: result = result + " "; break;
    }
    if (data < min) data = min;
    if (data > max) data = max;
    int arcColor = TFT_ORANGE;
    int compare = warn / data;
    if (compare == 0)
      arcColor = TFT_RED;
    else
      arcColor = TFT_ORANGE;
    tft.setTextColor(arcColor, TFT_BLACK);
    tft.drawString(result.c_str(), x + 10, y + 60, 2);
    int angle = map(data, min, max, 135, 225);
    if (data >= old_data[pidIndex])
      tft.drawSmoothArc(x + 80, y + 90, 80, 60, 134, angle, arcColor, TFT_DARKGREY, false);
    else
      tft.drawSmoothArc(x + 80, y + 90, 80, 60, angle + 1, 226, TFT_WHITE, TFT_DARKGREY, false);
    old_data[pidIndex] = data;
  }
}

void vBarMeter(int cell, byte pid) {
  int x = cell2_x[cell - 1];
  int w = screenWidth / 4;
  String label = pidConfig[pid][0];
  String unit  = pidConfig[pid][1];
  int max = pidConfig[pid][5].toInt();
  tft.drawRect(x, 0, w, screenHeight, TFT_DARKGREY);
  tft.fillRectVGradient(x + 2, 2, w - 3, screenHeight * 0.12 - 10, TFT_BLUE, 0x0011);
  tft.fillRect(x + 2, screenHeight * 0.12, w - 3, screenHeight - screenHeight * 0.24, TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  tft.drawCentreString(label, x + w / 2, 2, 2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(unit, x + 3, screenHeight * 0.12 - 8, 1);
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.drawCentreString("---", x + w / 2, screenHeight - (screenHeight * 0.12) + 1, 4);
  float smalltick = screenHeight * 0.75 / 50;
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  for (int i = 0; i < 51; i++) {
    tft.drawFastHLine(x + w / 3, screenHeight * 0.12 + smalltick * i + 3, 10, TFT_WHITE);
    if (i % 5 == 0) {
      tft.drawFastHLine(x + w / 3, screenHeight * 0.12 + smalltick * i + 3, 20, TFT_WHITE);
      if (i % 10 == 0) {
        int mark = max - (max * i * 2 / 100);
        tft.drawRightString(String(mark), x + w - 3, screenHeight * 0.12 + smalltick * i - 7, 2);
      }
    }
  }
  for (int barH = 0; barH < 183; barH++) {
    tft.fillRect(x + 5, 212 - barH, 20, barH, TFT_RED);
  }
  for (int barH = 182; barH >= 0; barH--) {
    tft.fillRect(x + 5, 29, 20, 183 - barH, TFT_BLACK);
  }
}

void plotVBar(int cell, float data, int warn, int min, int max, bool digit) {
  if (data != old_data[pidIndex]) {
    int x = cell2_x[cell - 1];
    int w = screenWidth / 4;
    if (data < min) data = min;
    if (data > max) data = max;
    int barColor = TFT_GREEN;
    int compare = warn / data;
    if (compare == 0)
      barColor = TFT_RED;
    else
      barColor = TFT_GREEN;
    int barH = map(data, min, max, 0, 182);
    if (data > old_data[pidIndex])
      tft.fillRectVGradient(x + 5, 212 - barH, 20, barH, barColor, 0x8000);
    else
      tft.fillRect(x + 5, 29, 20, 183 - barH, TFT_BLACK);
    tft.setTextColor(barColor, TFT_BLACK);
    String result = String(data, digit);
    switch (result.length()) {
      case 2: result = "   " + result + "   "; break;
      case 3: result = "  " + result + "  "; break;
      case 4: result = " " + result + " "; break;
    }
    tft.drawCentreString(result.c_str(), x + w / 2, screenHeight - (screenHeight * 0.12) + 1, 4);
    old_data[pidIndex] = data;
  }
}

void initScreen() {
#ifdef SERIAL_DEBUG
  Serial.printf("Display layout -> %d\n", layout);
#endif
  for (int i = 0; i < 7; i++) {
    pidList[i]        = pidConfig[pidInCell[layout][i]][2];
    pidReadSkip[i]    = pidConfig[pidInCell[layout][i]][6].toInt();
    pidCurrentSkip[i] = pidReadSkip[i];
    old_data[i]       = 0;
  }
  tft.fillScreen(TFT_BLACK);
  switch (layout) {
    case 0: {
      arcMeter(1, pidInCell[0][0]);
      arcMeter(2, pidInCell[0][1]);
      arcMeter(3, pidInCell[0][2]);
      numericMeter(7, pidInCell[0][3]);
      numericMeter(8, pidInCell[0][4]);
      numericMeter(9, pidInCell[0][5]);
    } break;
    case 1: {
      numericMeter(1, pidInCell[1][0]);
      numericMeter(2, pidInCell[1][1]);
      numericMeter(3, pidInCell[1][2]);
      vBarMeter(3, pidInCell[1][3]);
      vBarMeter(4, pidInCell[1][4]);
    } break;
    case 2: {
      vBarMeter(1, pidInCell[2][0]);
      numericMeter(4, pidInCell[2][1]);
      numericMeter(5, pidInCell[2][2]);
      numericMeter(6, pidInCell[2][3]);
      vBarMeter(4, pidInCell[2][4]);
    } break;
    case 3: {
      vBarMeter(1, pidInCell[3][0]);
      vBarMeter(2, pidInCell[3][1]);
      numericMeter(7, pidInCell[3][2]);
      numericMeter(8, pidInCell[3][3]);
      numericMeter(9, pidInCell[3][4]);
    } break;
    case 4: {
      vBarMeter(1, pidInCell[4][0]);
      vBarMeter(2, pidInCell[4][1]);
      vBarMeter(3, pidInCell[4][2]);
      vBarMeter(4, pidInCell[4][3]);
    } break;
  }
}

void getAB(String str) {
  if (str == "NO DATA\r\r>") {
    A = 0;
    B = 0;
  } else {
    uint8_t charcnt = pidList[pidIndex].length() / 2;
    String strs[8];
    uint8_t StringCount = 0;
    while (str.length() > 0) {
      int index = str.indexOf(' ');
      if (index == -1) {
        strs[StringCount++] = str;
        A = strtol(strs[charcnt].c_str(), NULL, 16);
        B = strtol(strs[charcnt + 1].c_str(), NULL, 16);
        break;
      } else {
        strs[StringCount++] = str.substring(0, index);
        str = str.substring(index + 1);
      }
    }
  }
}

void engine_onoff(int data, byte pid) {
  if (pidList[pid] == "010C") {
    if (data == 0)
      engine_off_count++;
    else
      engine_off_count = 0;
    if (engine_off_count > 20) {
      if (pref.getUShort("layout", false) != layout) {
        pref.putUShort("layout", layout);
      }
      show_spiffs_jpeg_image("/mypic.jpg", 0, 0);
      ledcWriteTone(buzzerChannel, 1500);
      delay(500);
      ledcWriteTone(buzzerChannel, 0);
      for (int i = 255; i > 0; i--) {
        ledcWrite(backlightChannel, i);
        delay(10);
      }
      tft.fillScreen(TFT_BLACK);
      tft.writecommand(0x10);
      esp_deep_sleep_start();
    }
  }
}

void updateMeter(uint8_t pidNo, String response) {
  String label = pidConfig[pidInCell[layout][pidNo]][0];
  byte formula = pidConfig[pidInCell[layout][pidNo]][3].toInt();
  int min      = pidConfig[pidInCell[layout][pidNo]][4].toInt();
  int max      = pidConfig[pidInCell[layout][pidNo]][5].toInt();
  bool digit   = pidConfig[pidInCell[layout][pidNo]][7].toInt();
  int warn     = warningValue[pidInCell[layout][pidNo]].toInt();

  getAB(response);
  float data = 0.0;
  switch (formula) {
    case 0: data = (A * 0.145) * 0.068948; break;
    case 1: data = (A - 40) * 1.0; break;
    case 2: data = A * 100.0 / 255; break;
    case 3: data = (256 * A + B) / 4.0; break;
    case 4: data = (256 * A + B) / 1000.0; break;
    case 5: data = (256 * A + B) / 16.0; break;
    case 6: data = ((256 * A + B) / 100) / 0.8; break;
  }

  switch (layout) {
    case 0: {
      switch (pidNo) {
        case 0: plotArc(1, label, data, warn, min, max, digit); break;
        case 1: plotArc(2, label, data, warn, min, max, digit); break;
        case 2: plotArc(3, label, data, warn, min, max, digit); break;
        case 3: plotNumeric(7, data, warn, digit); break;
        case 4: plotNumeric(8, data, warn, digit); break;
        case 5: plotNumeric(9, data, warn, digit); break;
        case 6: engine_onoff(data, pidNo); break;
      }
    } break;
    case 1: {
      switch (pidNo) {
        case 0: plotNumeric(1, data, warn, digit); break;
        case 1: plotNumeric(2, data, warn, digit); break;
        case 2: plotNumeric(3, data, warn, digit); break;
        case 3: plotVBar(3, data, warn, min, max, digit); break;
        case 4: plotVBar(4, data, warn, min, max, digit); break;
        case 5: engine_onoff(data, pidNo); break;
        case 6: engine_onoff(data, pidNo); break;
      }
    } break;
    case 2: {
      switch (pidNo) {
        case 0: plotVBar(1, data, warn, min, max, digit); break;
        case 1: plotNumeric(4, data, warn, digit); break;
        case 2: plotNumeric(5, data, warn, digit); break;
        case 3: plotNumeric(6, data, warn, digit); break;
        case 4: plotVBar(4, data, warn, min, max, digit); break;
        case 5: engine_onoff(data, pidNo); break;
        case 6: engine_onoff(data, pidNo); break;
      }
    } break;
    case 3: {
      switch (pidNo) {
        case 0: plotVBar(1, data, warn, min, max, digit); break;
        case 1: plotVBar(2, data, warn, min, max, digit); break;
        case 2: plotNumeric(7, data, warn, digit); break;
        case 3: plotNumeric(8, data, warn, digit); break;
        case 4: plotNumeric(9, data, warn, digit); break;
        case 5: engine_onoff(data, pidNo); break;
        case 6: engine_onoff(data, pidNo); break;
      }
    } break;
    case 4: {
      switch (pidNo) {
        case 0: plotVBar(1, data, warn, min, max, digit); break;
        case 1: plotVBar(2, data, warn, min, max, digit); break;
        case 2: plotVBar(3, data, warn, min, max, digit); break;
        case 3: plotVBar(4, data, warn, min, max, digit); break;
        case 4: engine_onoff(data, pidNo); break;
        case 5: engine_onoff(data, pidNo); break;
        case 6: engine_onoff(data, pidNo); break;
      }
    } break;
  }
  bt_message = "";
}
