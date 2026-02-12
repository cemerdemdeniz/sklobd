#include "config_menu.h"
#include "globals.h"
#include "pins.h"
#include "pid_config.h"
#include "image_data.h"
#include "image_render.h"
#include "system.h"
#include "audio.h"
#include "meter_display.h"

#include <Update.h>
#include <FS.h>
#include <SD.h>
#include <SPIFFS.h>

#define firmware_filename "/MEDevelop.bin"
#define mypic_filename "/mypic.jpg"
#define FORMAT_SPIFFS_IF_FAILED true

static void setWarning(int8_t index, int8_t change) {
  for (int i = 0; i < maxpidIndex + 1; i++) {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(parameterList[i][0], 0, 57 + (i * 16), 2);
    tft.drawRightString(parameterList[i][1], 319, 57 + (i * 16), 2);
    String result = "";
    if (i == 0) result = String(tempOffset);
    else result = warningValue[i - 1];
    switch (result.length()) {
      case 1: result = "   " + result; break;
      case 2: result = "  " + result; break;
      case 3: result = " " + result; break;
    }
    tft.drawRightString(result, 285, 57 + (i * 16), 2);
  }

  tft.setTextColor(TFT_BLACK, TFT_YELLOW);
  if (index == 0) {
    int min = -34;
    int max = 0;
    if (change == -1) {
      tempOffset = tempOffset - pidWarnStep[index];
      if (tempOffset < min) tempOffset = min;
    }
    if (change == 1) {
      tempOffset = tempOffset + pidWarnStep[index];
      if (tempOffset > max) tempOffset = max;
    }
    String result = String(tempOffset);
    switch (result.length()) {
      case 1: result = "   " + result; break;
      case 2: result = "  " + result; break;
      case 3: result = " " + result; break;
    }
    tft.drawRightString(result, 285, 57 + (index * 16), 2);
  } else {
    int min = pidConfig[index - 1][4].toInt();
    int max = pidConfig[index - 1][5].toInt();
    if (change == -1) {
      warningValue[index - 1] = String(warningValue[index - 1].toInt() - pidWarnStep[index]);
      if (warningValue[index - 1].toInt() < min) warningValue[index - 1] = String(min);
    }
    if (change == 1) {
      warningValue[index - 1] = String(warningValue[index - 1].toInt() + pidWarnStep[index]);
      if (warningValue[index - 1].toInt() > max) warningValue[index - 1] = String(max);
    }
    String result = warningValue[index - 1];
    switch (result.length()) {
      case 1: result = "   " + result; break;
      case 2: result = "  " + result; break;
      case 3: result = " " + result; break;
    }
    tft.drawRightString(result, 285, 57 + (index * 16), 2);
  }
  delay(300);
}

static void loadMyPic() {
  if (!SD.begin()) {
    tft.pushImage(129, 44, 60, 60, mirem);
    Serial.println("Micro SD Card not mounted!");
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawCentreString("Please insert Micro SD Card", 159, 120, 4);
  } else {
    Serial.println("Micro SD Card..OK");
    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
      Serial.println("Micro SD Card Error!");
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawCentreString("Micro SD Card Error!", 159, 120, 4);
    } else {
      if (!SPIFFS.begin(FORMAT_SPIFFS_IF_FAILED)) {
        Serial.println("Error: SPIFFS failed!");
        tft.setTextColor(TFT_WHITE, TFT_RED);
        tft.drawCentreString("Error: SPIFFS failed!", 159, 120, 4);
      } else {
        Serial.println("Deleting...\"mypic.jpg\"");
        SPIFFS.remove(mypic_filename);
        File sourceFile = SD.open(mypic_filename);
        if (sourceFile) {
          File destFile = SPIFFS.open(mypic_filename, FILE_WRITE);
          Serial.println("Copying...\"mypic.jpg\"");
          tft.setTextColor(TFT_BLACK, TFT_GREEN);
          tft.drawCentreString("Copying...\"mypic.jpg\"", 159, 120, 4);
          static uint8_t buf[512];
          while (sourceFile.read(buf, 512)) {
            destFile.write(buf, 512);
          }
          sourceFile.close();
          destFile.close();
          show_spiffs_jpeg_image(mypic_filename, 0, 0);
        } else {
          Serial.println("\"mypic.jpg\" not found!");
          tft.pushImage(130, 44, 60, 60, nofile);
          tft.setTextColor(TFT_WHITE, TFT_RED);
          tft.drawCentreString("\"mypic.jpg\" not found!", 159, 120, 4);
        }
      }
    }
  }
  SD.end();
  SPIFFS.end();
  beep();
}

static void performUpdate(Stream &updateSource, size_t updateSize) {
  if (Update.begin(updateSize, U_FLASH, LED_RED_PIN, LOW)) {
    tft.fillRoundRect(50, 61, 218, 28, 14, TFT_LIGHTGREY);
    tft.fillRect(59, 67, 200, 16, TFT_BLACK);

    Update.onProgress([&](size_t written, size_t total) {
      uint16_t progress = written * 100 / total;
      Serial.printf("Progress: %d \n", progress);
      tft.fillRectHGradient(59, 67, progress * 2, 16, TFT_RED, TFT_GREEN);
      ledcWriteTone(buzzerChannel, 20 * progress);
    });

    size_t written = Update.writeStream(updateSource);
    Serial.printf("%d bytes written", written);

    if (Update.end()) {
      if (Update.isFinished()) {
        Serial.println("Update Successful... restart");
        tft.setTextColor(TFT_BLACK, TFT_GREEN);
        tft.drawCentreString("Update Successful... restart", 159, 120, 4);
        beep();
        delay(1000);
        ESP.restart();
      } else {
        Serial.println("Error! Update not finished");
        tft.setTextColor(TFT_WHITE, TFT_RED);
        tft.drawCentreString("Error! Update not finished", 159, 120, 4);
      }
    } else {
      Serial.println("Error Occurred. Error #: " + String(Update.getError()));
    }
  } else {
    Serial.println("Not enough space to load firmware");
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawCentreString("Not enough space to load firmware", 159, 120, 4);
  }
}

static void updateFromFS(fs::FS &fs) {
  Serial.println("Loading firmware...");
  tft.setTextColor(TFT_WHITE, TFT_BLUE);
  tft.drawCentreString("Loading firmware...", 159, 120, 4);
  File updateBin = fs.open(firmware_filename);
  if (updateBin) {
    if (updateBin.isDirectory()) {
      Serial.println("\"MEDevelop.bin\" is not a file");
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawCentreString("\"MEDevelop.bin\" is not a file", 159, 120, 4);
      updateBin.close();
      return;
    }
    size_t updateSize = updateBin.size();
    if (updateSize > 0) {
      Serial.println("Updating... please wait");
      tft.setTextColor(TFT_WHITE, TFT_BLUE);
      tft.drawCentreString("Updating... please wait", 159, 120, 4);
      performUpdate(updateBin, updateSize);
    } else {
      Serial.println("Error! file is empty");
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawCentreString("Error! file is empty", 159, 120, 4);
    }
    updateBin.close();
    fs.remove(firmware_filename);
  } else {
    Serial.println("Firmware not found!");
    tft.pushImage(130, 44, 60, 60, nofile);
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawCentreString("Firmware not found!", 159, 120, 4);
  }
}

static void updateFirmware() {
  if (!SD.begin()) {
    Serial.println("Micro SD Card not mounted!");
    tft.pushImage(129, 44, 60, 60, sdcard);
    tft.setTextColor(TFT_WHITE, TFT_RED);
    tft.drawCentreString("Please insert Micro SD Card", 159, 120, 4);
  } else {
    Serial.println("Micro SD Card..OK");
    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
      Serial.println("Micro SD Card Error!");
      tft.setTextColor(TFT_WHITE, TFT_RED);
      tft.drawCentreString("Micro SD Card Error!", 159, 120, 4);
    } else {
      updateFromFS(SD);
    }
  }
  SD.end();
  beep();
}

static void listMenu(uint8_t choice) {
  if (showsystem) tft.pushImage(0, 42, 25, 25, switchon);
  else tft.pushImage(0, 42, 25, 25, switchoff);
  tft.pushImage(0, 74, 25, 25, image);
  tft.pushImage(0, 106, 25, 25, cpu);
  tft.pushImage(0, 138, 25, 25, warning);
  tft.pushImage(0, 170, 25, 25, about);
  tft.pushImage(159, 170, 25, 25, quit);
  for (uint8_t i = 0; i < 6; i++) {
    if (choice == i) tft.setTextColor(TFT_WHITE, TFT_BLUE);
    else tft.setTextColor(TFT_WHITE, TFT_BLACK);
    if (i < 5) tft.drawString(menuList[i], 32, 42 + 32 * i, 4);
    else tft.drawString(menuList[i], 191, 42 + 32 * (i - 1), 4);
  }
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawString("Next Menu -> Press & Release Button", 0, 207, 2);
  tft.drawString("Select    -> Press & Hold Button", 0, 223, 2);
}

void configMenu() {
  uint8_t select = 0;
  bool pressed = false;
  long holdtimer = 0;
  bool currentFlag = showsystem;
  beep();
  tft.fillScreen(TFT_BLACK);
  tft.fillRectVGradient(0, 0, 320, 26, TFT_ORANGE, 0xfc00);
  tft.setTextColor(TFT_BLACK);
  tft.drawCentreString("[---   Configuration Menu   ---]", 159, 0, 4);

  listMenu(select);
  delay(1000);

  while (true) {
    if (digitalRead(SELECTOR_PIN) == LOW) {
      if (!pressed) {
        pressed = true;
        holdtimer = millis();
      } else if (holdtimer - millis() > 3000) {
        // TOGGLE SHOW SYSTEM STATUS
        if (select == 0) {
          beep();
          showsystem = !showsystem;
          tft.setTextColor(TFT_WHITE, TFT_BLUE);
          if (showsystem) tft.pushImage(0, 42, 25, 25, switchon);
          else tft.pushImage(0, 42, 25, 25, switchoff);
        }
        // LOAD MY PIC
        if (select == 1) {
          clickSound();
          tft.fillRect(0, 30, 320, 180, TFT_BLACK);
          loadMyPic();
          tft.setTextColor(TFT_BLACK, TFT_WHITE);
          tft.drawCentreString("[- Press button to exit -]", 159, 180, 2);
          while (digitalRead(SELECTOR_PIN) == HIGH) {
            checkCPUTemp();
            autoDim();
          }
          tft.fillScreen(TFT_BLACK);
          tft.setTextColor(TFT_BLACK, TFT_ORANGE);
          tft.drawCentreString("[---   Configuration Menu   ---]", 159, 0, 4);
          listMenu(select);
        }
        // UPDATE FIRMWARE
        if (select == 2) {
          clickSound();
          tft.fillRect(0, 30, 320, 180, TFT_BLACK);
          tft.setTextColor(TFT_BLACK, TFT_WHITE);
          tft.drawCentreString("[- Press button to SAVE and Exit -]", 159, 180, 2);
          updateFirmware();
          while (digitalRead(SELECTOR_PIN) == HIGH) {
            checkCPUTemp();
            autoDim();
          }
          tft.fillRect(0, 30, 320, 210, TFT_BLACK);
          listMenu(select);
        }
        // WARNING SETTING
        if (select == 3) {
          int8_t warningMenuIndex = 0;
          int8_t inc_dec = 0;
          clickSound();
          tft.fillRect(0, 30, 320, 210, TFT_BLACK);
          tft.setTextColor(TFT_WHITE, TFT_BLACK);
          tft.drawCentreString("[ Warning Parameter Setting]", 159, 30, 2);
          tft.drawFastHLine(0, 50, 320, TFT_RED);
          tft.setTextColor(TFT_WHITE, TFT_RED);
          tft.drawCentreString("[- Press button to Save & Exit -]", 159, 190, 2);
          for (int i = 0; i < 5; i++)
            tft.fillRoundRect(i * 64, 211, 60, 30, 5, TFT_NAVY);
          tft.setTextColor(TFT_WHITE);
          tft.drawCentreString("DEFAULT", 31, 217, 2);
          tft.drawCentreString("^ PREV", 95, 217, 2);
          tft.drawCentreString("NEXT v", 159, 217, 2);
          tft.drawCentreString("-", 223, 206, 6);
          tft.fillRect(286, 219, 3, 16, TFT_WHITE);
          tft.fillRect(280, 225, 16, 3, TFT_WHITE);
          setWarning(warningMenuIndex, inc_dec);
          delay(500);
          while (digitalRead(SELECTOR_PIN) == HIGH) {
            checkCPUTemp();
            autoDim();
            uint16_t x, y;
            uint8_t gesture;
            bool touched = touch.getTouch(&x, &y, &gesture);
            if (touched && (x > 0)) {
              clickSound();
#ifdef SERIAL_DEBUG
              Serial.printf("%d - %d\n", x, y);
#endif
              if (y < 64) {
                tempOffset = factoryTempOffset;
                for (int i = 0; i < maxpidIndex; i++) warningValue[i] = pidConfig[i][8];
              }
              if ((y >= 64) && (y < 128)) warningMenuIndex--;
              if ((y >= 128) && (y < 192)) warningMenuIndex++;
              if ((y >= 192) && (y < 256)) inc_dec = -1;
              if ((y >= 256) && (y < 320)) inc_dec = 1;
              if (warningMenuIndex == maxpidIndex + 1) warningMenuIndex = 0;
              if (warningMenuIndex < 0) warningMenuIndex = maxpidIndex;
              setWarning(warningMenuIndex, inc_dec);
              inc_dec = 0;
            }
          }
          pref.putInt("tempOffset", tempOffset);
          for (int i = 0; i < maxpidIndex; i++) {
            pref.putString(pidConfig[i][0].c_str(), warningValue[i]);
          }
          tft.setTextColor(TFT_BLACK, TFT_GREEN);
          tft.drawCentreString("Parameters Saved.", 159, 120, 4);
          beep();
          delay(1000);
          tft.fillRect(0, 30, 320, 210, TFT_BLACK);
          listMenu(select);
        }
        // ABOUT
        if (select == 4) {
          clickSound();
          tft.fillRect(0, 30, 320, 180, TFT_BLACK);
          tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
          tft.drawString("Firmware build date", 0, 37, 2);
          tft.drawRightString(compile_date, 319, 37, 2);
          tft.drawFastHLine(0, 61, 320, TFT_RED);
          tft.drawString("MAP/ENG LOAD/ECT/EOT/TFT/ENG SPD/PCM Volt", 0, 69, 2);
          String txt = "Warning, Automatic Dim/OnOff/O\xE7verheat Shutdown";
          tft.drawString(txt, 0, 85, 2);
          tft.drawString("* FW-\"MEDevelop.bin\" / Image-\"mypic.jpg\"", 0, 101, 2);
          tft.drawString("* Youtube : www.youtube.com/", 0, 133, 2);
          tft.drawString("* Facebook : www.facebook.com/", 0, 149, 2);
          tft.setTextColor(TFT_BLACK, TFT_WHITE);
          tft.drawCentreString("[- Press button to exit -]", 159, 180, 2);
          delay(500);
          while (digitalRead(SELECTOR_PIN) == HIGH) {
            starwars();
          }
          tft.fillRect(0, 30, 320, 210, TFT_BLACK);
          listMenu(select);
        }
        // EXIT
        if (select == 5) {
          clickSound();
          if (showsystem != currentFlag) {
            pref.putBool("showsystem", showsystem);
          }
          break;
        }
        pressed = false;
      }
      delay(250);
    } else {
      if (pressed) {
        select++;
        if (select == 6) select = 0;
        listMenu(select);
        clickSound();
        pressed = false;
        delay(200);
      }
    }
    checkCPUTemp();
    autoDim();
  }
  tft.fillScreen(TFT_BLACK);
}
