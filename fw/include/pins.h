#pragma once

// ================= I2C BUS =================
#define I2C_SDA_PIN            38
#define I2C_SCL_PIN            39

// I2C device addresses
#define I2C_INPUT_PCF8575       0x24
#define I2C_OUTPUT_PCF8575      0x25



#define I2C_ADDR_RTC_DS3231    0x68
#define I2C_ADDR_SSD1306       0x3C
#define I2C_ADDR_ADS1115       0x48

// ================= ADS1115 channels =================
#define ADS1115_CH_A1          0   // DC 0–5V
#define ADS1115_CH_A2          1   // DC 0–5V
#define ADS1115_CH_A3          2   // DC 4–20mA
#define ADS1115_CH_A4          3   // DC 4–20mA

// ================= 1-WIRE GPIOs =================
#define ONEWIRE_1_GPIO         40
#define ONEWIRE_2_GPIO         15
#define ONEWIRE_3_GPIO         48
#define ONEWIRE_4_GPIO         47

// ================= FREE GPIOs =================
#define FREE_GPIO_1            13
#define FREE_GPIO_2            14
#define FREE_GPIO_3            21


// ================= RS485 =================
#define RS485_RX_PIN           8
#define RS485_TX_PIN           18

// ================= Tuya module =================
#define TUYA_RX_PIN            17
#define TUYA_TX_PIN            16

// ================= SD CARD =================
#define SD_MOSI_PIN            10
#define SD_SCK_PIN             11
#define SD_MISO_PIN            12
#define SD_CS_PIN              9
#define SD_CD_PIN              5   // chung với RF433_RX


// ================= STATUS LED (tùy chọn) =================
#define STATUS_LED_PIN         ONEWIRE_1_GPIO

