#include "pid_config.h"

const String elm327Init[8] = { "ATWS", "ATBRD23", "ATAT2", "ATL0", "ATH0", "ATSP0", "ATE0" };
const uint8_t elm327InitCount = array_length(elm327Init);

const String pidConfig[7][9] = {
  { "ENG LOAD", "%", "0104", "2", "0", "100", "0", "0", "80" },
  { "Coolant", "`C", "0105", "1", "0", "120", "3", "0", "99" },
  { "MAP", "Bar", "010B", "0", "0", "40", "0", "1", "2.7" },
  { "ENG SPD", "rpm", "010C", "3", "0", "5000", "0", "0", "4000" },
  { "PCM Volt", "volt", "0142", "4", "0", "16", "1", "1", "15" },
  { "Oil", "`C", "2130", "1", "0", "120", "3", "0", "99" },
  { "HP", "bhp", "0110", "6", "0", "300", "0", "1", "300" }
};

const byte pidInCell[5][7] = {
  { 0, 2, 3, 1, 5, 6, 3 },
  { 1, 5, 6, 3, 2, 4, 3 },
  { 2, 1, 5, 6, 4, 0, 3 },
  { 2, 0, 1, 5, 6, 4, 3 },
  { 1, 5, 6, 4, 0, 2, 3 },
};

const int8_t factoryTempOffset = -34;

const String menuList[6] = {
  "Show pid/s & CPU Temp",
  "Load my pic 320x240 px",
  "Update firmware",
  "Warning setting",
  "About",
  "Exit"
};

const String parameterList[8][2] = {
  {"CPU Overheat Temperature 55`c , offset "," `c  "},
  {"- Engine Load"," %  "},
  {"- Coolant Temperature"," `c  "},
  {"- Manifold Air Pressure"," Bar "},
  {"- Engine Speed"," rpm "},
  {"- PCM Voltage"," volt"},
  {"- Engine Oil Temperature"," `c  "},
  {"- Horse Power"," HP  "}
};

const int pidWarnStep[8] = {1, 5, 1, 5, 500, 1, 1, 1};
