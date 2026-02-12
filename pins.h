#ifndef PINS_H
#define PINS_H

// Touchscreen I2C pins
#define I2C_SDA 33
#define I2C_SCL 32
#define TP_RST 25
#define TP_INT 21

// Analog / Digital pins
#define ADC_PIN 35
#define LED_RED_PIN 4
#define LED_GREEN_PIN 16
#define LED_BLUE_PIN 17
#define LDR_PIN 34
#define BUZZER_PIN 26
#define SELECTOR_PIN 0

// PWM channels
#define backlightChannel 0
#define buzzerChannel 2

// Display colours & timing
#define TFT_GREY 0x5AEB
#define LOOP_PERIOD 100

#endif
