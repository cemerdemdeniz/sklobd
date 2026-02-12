#include "globals.h"

// Hardware objects
Preferences      pref;
TFT_eSPI         tft = TFT_eSPI();
CST820           touch(I2C_SDA, I2C_SCL, TP_RST, TP_INT);
BluetoothSerial  BTSerial;

// Display geometry (landscape, matches TFT_eSPI defaults before rotation)
const uint16_t screenWidth  = 320;
const uint16_t screenHeight = 240;

// Build info
const char compile_date[] = __DATE__ " - " __TIME__;

// ELM327 state
uint8_t initIndex = 0;

// PID reading state
uint8_t layout   = 0;
uint8_t pidIndex = 0;
bool    prompt   = false;
bool    skip     = false;
uint8_t A        = 0;
uint8_t B        = 0;
uint8_t pidRead  = 0;

// Timing
uint32_t updateTime = 3;
long     runtime    = 0;
long     holdtime   = 0;

// Display / UI state
bool    dim        = false;
uint8_t LIGHT_LEVEL = 40;
bool    press      = false;
bool    showsystem = false;
float   tempRead   = 0.0;
int8_t  tempOffset = 0;

// Communication buffers
String bt_message = "";
String se_message = "";

// Bluetooth discovery
String        deviceName[8]  = { "", "", "", "", "", "", "", "" };
String        deviceAddr[8]  = { "", "", "", "", "", "", "", "" };
int           btDeviceCount  = 0;
esp_bd_addr_t client_addr    = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
String        client_name    = "DESKTOP-SI08MK1";
esp_spp_sec_t  sec_mask      = ESP_SPP_SEC_NONE;
esp_spp_role_t role          = ESP_SPP_ROLE_SLAVE;
bool          foundOBD2      = false;

// Warning thresholds
String warningValue[7] = { "80", "99", "2.7", "4000", "15", "99", "300" };
