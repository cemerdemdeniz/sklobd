#include "system.h"
#include "globals.h"
#include "pins.h"
#include "image_data.h"

// Module-local state
static String line[12] = { "", "", "", "", "", "", "", "", "", "", "", "" };
static uint8_t low_count  = 0;
static uint8_t high_count = 0;

void checkCPUTemp() {
  if (temprature_sens_read() != 128) {
    tempRead = (temprature_sens_read() - 32) / 1.8 + tempOffset;
#ifdef SERIAL_DEBUG
    Serial.print(tempRead, 1);
    Serial.println("°c");
#endif
    if (tempRead >= tempOverheat) {
      Serial.printf("CPU Overheat Shutdown at %d°C\n", tempOverheat);
      tft.fillRectVGradient(0, 0, 320, 240, TFT_RED, TFT_BLACK);
      tft.pushImage(127, 5, 64, 64, overheat, TFT_RED);
      tft.setTextColor(TFT_WHITE);
      tft.drawCentreString("CPU Overheat Shutdown!", 159, 75, 4);
      tft.setTextColor(TFT_WHITE, TFT_BLUE);
      tft.drawCentreString("Auto-restart within 3 minutes", 159, 140, 4);
      tft.drawCentreString("OR", 159, 170, 4);
      tft.drawCentreString("Press button to restart", 159, 200, 4);
      ledcWriteTone(buzzerChannel, 1500);
      delay(5000);
      ledcWriteTone(buzzerChannel, 0);
      tft.fillScreen(TFT_BLACK);
      tft.writecommand(0x10);  // TFT sleep
      esp_sleep_enable_timer_wakeup(SLEEP_DURATION);
      esp_sleep_enable_ext0_wakeup(GPIO_NUM_27, LOW);
      esp_deep_sleep_start();
    }
  }
}

void Terminal(String texts, int x, int y, int w, int h) {
  int max_line = round((h - y) / 16.0);
  tft.fillRect(x, y, x + w, y + h, TFT_BLACK);
  tft.setTextColor(TFT_WHITE);
  for (int i = 0; i < max_line; i++) {
    if (i <= max_line - 2) {
      line[i] = line[i + 1];
    } else {
      line[i] = texts;
    }
    tft.drawString(line[i], x, i * 20 + y, 2);
  }
  bt_message = "";
}

void autoDim() {
  int light = analogRead(LDR_PIN);
  if (light > LIGHT_LEVEL) {
    low_count++;
    if (low_count > 10) {
      low_count = 10;
      if (!dim) {
        ledcWrite(backlightChannel, 50);
        dim = true;
#ifdef SERIAL_DEBUG
        Serial.println("Backlight -> dim");
#endif
      }
    }
    high_count = 0;
  } else {
    high_count++;
    if (high_count > 10) {
      high_count = 10;
      if (dim) {
        ledcWrite(backlightChannel, 255);
        dim = false;
#ifdef SERIAL_DEBUG
        Serial.println("Backlight -> bright");
#endif
      }
    }
    low_count = 0;
  }
}
