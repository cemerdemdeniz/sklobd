//*/
//--- FLAG SETTING ----- for debugging
//#define TERMINAL //terminal mode (no gauge)
//#define SERIAL_DEBUG //to show data in serial port
//#define SKIP_CONNECTION //skip elm327 BT connection to view meter

// Core modules
#include "pins.h"
#include "pid_config.h"
#include "globals.h"

// Image data definitions (included once here for external linkage)
#include "image.h"

// Feature modules
#include "image_render.h"
#include "system.h"
#include "audio.h"
#include "bluetooth_obd.h"
#include "meter_display.h"
#include "config_menu.h"

#include <SPI.h>

//#### SETUP ########
void setup(void) {
  analogSetAttenuation(ADC_0db);
  pinMode(LDR_PIN, ANALOG);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(SELECTOR_PIN, INPUT_PULLUP);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_BLUE_PIN, OUTPUT);
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(LED_BLUE_PIN, HIGH);

  ledcSetup(buzzerChannel, 1500, 10);
  ledcSetup(backlightChannel, 12000, 8);
  ledcAttachPin(BUZZER_PIN, buzzerChannel);

  Serial.begin(115200);
  psramInit();
  Serial.println("\n---------------------------------------\n");
  Serial.printf("Free Internal Heap %d/%d\n", ESP.getFreeHeap(), ESP.getHeapSize());
  Serial.printf("Free SPIRam Heap %d/%d\n", ESP.getFreePsram(), ESP.getPsramSize());
  Serial.printf("ChipRevision %d, Cpu Freq %d, SDK Version %s\n", ESP.getChipRevision(), ESP.getCpuFreqMHz(), ESP.getSdkVersion());
  Serial.printf("Flash Size %d, Flash Speed %d\n", ESP.getFlashChipSize(), ESP.getFlashChipSpeed());
  Serial.println("\n---------------------------------------\n");
  Serial.println("<< MirEmPerformance >>");
  Serial.print("by Emre Sakal -> ");
  Serial.println(compile_date);

  tft.init();
  tft.setRotation(1);
  touch.begin();
  tft.setSwapBytes(true);
  delay(3000);

  ledcAttachPin(TFT_BL, backlightChannel);
  for (int i = 150; i > 0; i--) {
    ledcWrite(backlightChannel, i);
    delay(10);
  }
  digitalWrite(LED_RED_PIN, HIGH);
  tft.fillScreen(TFT_BLACK);
  tft.fillRect(0, 0, 320, 26, TFT_ORANGE);
  tft.setTextColor(TFT_WHITE);
  tft.drawCentreString("< MirEmPerformance Gauge >", 159, 0, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLUE);
  tft.drawString("by EM Build -> ", 0, 26, 2);
  tft.setTextColor(TFT_WHITE, TFT_ORANGE);
  tft.drawRightString(compile_date, 319, 26, 2);
  ledcWrite(backlightChannel, 150);

  pref.begin("setting", false);
  layout = pref.getUShort("layout", 0);
  if (layout > max_layout) layout = 0;
  showsystem = pref.getBool("showsystem", false);
  tempOffset = pref.getInt("tempOffset", 0);
  for (int i = 0; i < maxpidIndex; i++) {
    warningValue[i] = pref.getString(pidConfig[i][0].c_str(), pidConfig[i][8]);
  }

  if (!BTSerial.begin("EMPERFORMANCE", true)) {
    Serial.println("Bluetooth..error!");
    Terminal("Bluetooth..error!", 0, 48, 320, 191);
    abort();
  } else {
    Serial.println("Bluetooth..OK");
    Terminal("Bluetooth..OK", 0, 48, 320, 191);
  }
  runtime = millis();
#ifdef SKIP_CONNECTION
  foundOBD2 = true;
#endif
}

//###################################
void loop() {
  // Button handling
  if (digitalRead(SELECTOR_PIN) == LOW) {
    if (!press) {
      press = true;
      holdtime = millis();
    } else if (holdtime - millis() > 3000) {
      configMenu();
      press = false;
      if (foundOBD2) initScreen();
    }
    delay(200);
  } else {
    if ((press) && (foundOBD2) && (SlideLeft)) {
      layout++;
      if (layout == max_layout) layout = 0;
      ledcWriteTone(buzzerChannel, 5000);
      delay(5);
      ledcWriteTone(buzzerChannel, 0);
      initScreen();

      String*  pidList        = getMeterPidList();
      uint8_t* pidCurrentSkip = getMeterPidCurrentSkip();
      uint8_t* pidReadSkip    = getMeterPidReadSkip();

      engine_off_count_reset();
      BTSerial.flush();
      bt_message = "";
      skip = false;
      pidIndex = maxpidIndex - 1;
      for (int i = 0; i < maxpidIndex - 1; i++) resetOldData(i);
      press = false;
      delay(200);
      prompt = true;
    }
  }

  // Reading Bluetooth
  while (BTSerial.available() > 0) {
    char incomingChar = BTSerial.read();
    bt_message = bt_message + incomingChar;
    if (incomingChar == '>') {
#ifdef SERIAL_DEBUG
      Serial.println(bt_message);
#endif
#ifdef TERMINAL
      getAB(bt_message);
      Terminal(bt_message + "->" + String(A) + "," + String(B), 0, 48, 320, 191);
#endif
      BTSerial.flush();
      prompt = true;
    }
  }

  // Reading Serial port
  if (Serial.available() > 0) {
    char incomingChar = Serial.read();
    if ((incomingChar != '\r') && (incomingChar != '\n')) {
      se_message = se_message + incomingChar;
    } else {
      if (se_message != "") {
#ifdef TERMINAL
        Terminal(se_message, 0, 48, 320, 191);
#endif
        BTSerial.print(se_message + "\r");
        se_message = "";
        Serial.flush();
      }
    }
  }

  // Init ELM327
  if (!foundOBD2) {
    scanBTdevice();
    autoDim();
  }

  // Communicate with ELM327
  if (prompt) {
    prompt = false;

    if (initIndex < elm327InitCount) {
      BTSerial.print(elm327Init[initIndex] + "\r");
      initIndex++;
      if (initIndex == elm327InitCount) {
        initScreen();
        ledcWriteTone(buzzerChannel, 2000);
        delay(50);
        ledcWriteTone(buzzerChannel, 0);
        delay(50);
        ledcWriteTone(buzzerChannel, 2000);
        delay(50);
        ledcWriteTone(buzzerChannel, 0);
      }
    } else {
      String*  pidList        = getMeterPidList();
      uint8_t* pidCurrentSkip = getMeterPidCurrentSkip();
      uint8_t* pidReadSkip    = getMeterPidReadSkip();

#ifdef TERMINAL
#else
      if (!skip) {
        updateMeter(pidIndex, bt_message);
        pidRead++;
      }
#endif
      pidIndex++;
      if (pidIndex >= maxpidIndex) {
        pidIndex = 0;
        autoDim();
        checkCPUTemp();
        if (showsystem) {
          String status = String(pidRead * 1000.0 / (millis() - runtime), 0) + " p/s " + String(tempRead, 1) + "`c";
          tft.setTextColor(TFT_YELLOW, TFT_BLACK);
          tft.drawCentreString(status.c_str(), 159, 0, 2);
          runtime = millis();
        }
        pidRead = 0;
      }
      if (pidCurrentSkip[pidIndex] <= 0) {
        pidCurrentSkip[pidIndex] = pidReadSkip[pidIndex];
        skip = false;
        BTSerial.print(pidList[pidIndex] + "\r");
      } else {
        pidCurrentSkip[pidIndex] = pidCurrentSkip[pidIndex] - 1;
        prompt = true;
        skip = true;
      }
    }
  }
}
