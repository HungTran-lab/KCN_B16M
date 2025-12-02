#pragma once

#include <Arduino.h>

// ================== CẤU HÌNH PCF8575 ==================

// Số lượng FET & Sensor
#define NUM_FETS      16
#define NUM_SENSORS   16

// PCF8575 pin index (0..15)

// P0..P7  -> FET1..FET8
#define FET1_PCF_PIN      0
#define FET2_PCF_PIN      1
#define FET3_PCF_PIN      2
#define FET4_PCF_PIN      3
#define FET5_PCF_PIN      4
#define FET6_PCF_PIN      5
#define FET7_PCF_PIN      6
#define FET8_PCF_PIN      7
#define FET9_PCF_PIN      8
#define FET10_PCF_PIN      9
#define FET11_PCF_PIN      10
#define FET12_PCF_PIN      11
#define FET13_PCF_PIN      12
#define FET14_PCF_PIN      13
#define FET15_PCF_PIN      14
#define FET16_PCF_PIN      15


// P8..P15 -> Sensor1..Sensor8
#define SENSOR1_PCF_PIN   0
#define SENSOR2_PCF_PIN   1
#define SENSOR3_PCF_PIN   2
#define SENSOR4_PCF_PIN   3
#define SENSOR5_PCF_PIN   4
#define SENSOR6_PCF_PIN   5
#define SENSOR7_PCF_PIN   6
#define SENSOR8_PCF_PIN   7
#define SENSOR9_PCF_PIN   8
#define SENSOR10_PCF_PIN   9
#define SENSOR11_PCF_PIN  10
#define SENSOR12_PCF_PIN   11
#define SENSOR13_PCF_PIN   12
#define SENSOR14_PCF_PIN   13
#define SENSOR15_PCF_PIN   14
#define SENSOR16_PCF_PIN   15

const uint8_t FET_PINS[NUM_FETS] = {
  FET1_PCF_PIN,  FET2_PCF_PIN,  FET3_PCF_PIN,  FET4_PCF_PIN,
  FET5_PCF_PIN,  FET6_PCF_PIN,  FET7_PCF_PIN,  FET8_PCF_PIN,
  FET9_PCF_PIN,  FET10_PCF_PIN, FET11_PCF_PIN, FET12_PCF_PIN,
  FET13_PCF_PIN, FET14_PCF_PIN, FET15_PCF_PIN, FET16_PCF_PIN
};

const uint8_t SENSOR_PINS[NUM_SENSORS] = {
  SENSOR1_PCF_PIN,  SENSOR2_PCF_PIN,  SENSOR3_PCF_PIN,  SENSOR4_PCF_PIN,
  SENSOR5_PCF_PIN,  SENSOR6_PCF_PIN,  SENSOR7_PCF_PIN,  SENSOR8_PCF_PIN,
  SENSOR9_PCF_PIN,  SENSOR10_PCF_PIN, SENSOR11_PCF_PIN, SENSOR12_PCF_PIN,
  SENSOR13_PCF_PIN, SENSOR14_PCF_PIN, SENSOR15_PCF_PIN, SENSOR16_PCF_PIN
};


// Mức tác động (active level)
// FET (MOSFET) thường active ở mức LOW (tùy board, bạn có thể đảo lại)
#define FET_ACTIVE_LEVEL      LOW     // LOW = FET ON
#define FET_INACTIVE_LEVEL    HIGH    // HIGH = FET OFF

// Sensor qua opto/PCF thường active-low (0 = có tín hiệu)
#define SENSOR_ACTIVE_LEVEL   LOW
#define SENSOR_INACTIVE_LEVEL HIGH

