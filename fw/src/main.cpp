#include <Arduino.h>
#include <Wire.h>

#include "pins.h"
#include "config.h"
#include "PCF8575Lite.h"

#include <Adafruit_ADS1X15.h>
#include <Adafruit_SSD1306.h>

// ========== PCF8575 ==========
PCF8575Lite pcf_in(I2C_INPUT_PCF8575, Wire);
PCF8575Lite pcf_out(I2C_OUTPUT_PCF8575, Wire);

// ========== ADS1115 ==========
Adafruit_ADS1115 ads;

// ========== OLED ==========
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

String oledLine1 = "";
String oledLine2 = "";

// ====================== FET ======================
void fetWriteChannel(uint8_t channel, bool on)
{
  if (channel < 1 || channel > NUM_FETS)
  {
    Serial.println("! FET channel out of range");
    return;
  }

  uint8_t pin = FET_PINS[channel - 1];
  pcf_out.pinMode(pin, OUTPUT);
  pcf_out.digitalWrite(pin, on ? FET_ACTIVE_LEVEL : FET_INACTIVE_LEVEL);

  Serial.printf("FET %u = %s\n", channel, on ? "ON" : "OFF");
}

void fetWriteAll(bool on)
{
  for (uint8_t i = 0; i < NUM_FETS; i++)
  {
    uint8_t pin = FET_PINS[i];
    pcf_out.pinMode(pin, OUTPUT);
    pcf_out.digitalWrite(pin, on ? FET_ACTIVE_LEVEL : FET_INACTIVE_LEVEL);
  }
}

// ====================== SENSOR ======================
bool sensorReadChannel(uint8_t channel)
{
  if (channel < 1 || channel > NUM_SENSORS)
  {
    Serial.println("! Sensor channel out of range");
    return false;
  }

  uint8_t pin = SENSOR_PINS[channel - 1];
  pcf_in.pinMode(pin, INPUT);

  int v = pcf_in.digitalRead(pin);
  return (v == SENSOR_ACTIVE_LEVEL);   // active-low
}

// ====================== SIO (GPIO) ======================
void sioInit()
{
  pinMode(FREE_GPIO_1, OUTPUT);
  pinMode(FREE_GPIO_2, OUTPUT);
  pinMode(FREE_GPIO_3, OUTPUT);

  digitalWrite(FREE_GPIO_1, LOW);
  digitalWrite(FREE_GPIO_2, LOW);
  digitalWrite(FREE_GPIO_3, LOW);
}

void sioWrite(uint8_t idx, bool on)
{
  uint8_t pin = 0;

  switch (idx)
  {
    case 1: pin = FREE_GPIO_1; break;
    case 2: pin = FREE_GPIO_2; break;
    case 3: pin = FREE_GPIO_3; break;
    default:
      Serial.println("! SIO index out of range");
      return;
  }

  digitalWrite(pin, on ? HIGH : LOW);
  Serial.printf("SIO%u = %s\n", idx, on ? "ON" : "OFF");
}

bool sioRead(uint8_t idx)
{
  switch (idx)
  {
    case 1: return digitalRead(FREE_GPIO_1);
    case 2: return digitalRead(FREE_GPIO_2);
    case 3: return digitalRead(FREE_GPIO_3);
    default: return false;
  }
}

// ====================== ADS1115 ======================
bool readAdsVoltage(uint8_t ch, float &v)
{
  int16_t raw = ads.readADC_SingleEnded(ch);
  v = raw * 0.0001875f;
  return true;
}

float scaleA1A2_toVin(float vAdc)
{
  return vAdc * (5.0f / 3.3f);
}

float scaleA3A4_to_mA(float vAdc)
{
  float vin = vAdc * (5.0f / 3.3f);
  float i = vin / 250.0f * 1000.0f;
  return i;
}

// ====================== OLED ======================
void oledUpdate()
{
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 8);
  display.println(oledLine1);

  display.setCursor(0, 40);
  display.println(oledLine2);

  display.display();
}

void oledSetLine(uint8_t line, const String &txt)
{
  if (line == 1)
    oledLine1 = txt;
  else if (line == 2)
    oledLine2 = txt;

  oledUpdate();
  Serial.printf("OLED L%u: %s\n", line, txt.c_str());
}

// ====================== HELP ======================
void printHelp()
{
  Serial.println(F("Commands:"));
  Serial.println(F("  READ            → STATUS;ADC=a1,a2,a3,a4;S=1,0,...;"));
  Serial.println(F("  ADS             → ADS;A0=xxx;A1=xxx;"));
  Serial.println(F("  R1 ON / R1 OFF  → Relay/FET control"));
  Serial.println(F("  OL1 <text>      → OLED line 1"));
  Serial.println(F("  OL2 <text>      → OLED line 2"));
  Serial.println(F("  SIO1 ON / OFF   → GPIO spare"));
  Serial.println();
}

// ====================== READ ======================
void handleReadCommand()
{
  float v1_adc, v2_adc, v3_adc, v4_adc;

  readAdsVoltage(ADS1115_CH_A1, v1_adc);
  readAdsVoltage(ADS1115_CH_A2, v2_adc);
  readAdsVoltage(ADS1115_CH_A3, v3_adc);
  readAdsVoltage(ADS1115_CH_A4, v4_adc);

  int a1 = scaleA1A2_toVin(v1_adc) * 1000.0;
  int a2 = scaleA1A2_toVin(v2_adc) * 1000.0;
  int a3 = scaleA3A4_to_mA(v3_adc) * 100.0;
  int a4 = scaleA3A4_to_mA(v4_adc) * 100.0;

  Serial.print("STATUS;ADC=");
  Serial.printf("%d,%d,%d,%d;", a1, a2, a3, a4);

  Serial.print("S=");
  for (int i = 1; i <= NUM_SENSORS; i++)
  {
    Serial.print(sensorReadChannel(i) ? 1 : 0);
    if (i < NUM_SENSORS) Serial.print(",");
  }
  Serial.println(";");
}

// ====================== ADS ======================
void handleAdsCommand()
{
  float v1_adc, v2_adc;
  readAdsVoltage(ADS1115_CH_A1, v1_adc);
  readAdsVoltage(ADS1115_CH_A2, v2_adc);

  int a0 = scaleA1A2_toVin(v1_adc) * 1000.0;
  int a1 = scaleA1A2_toVin(v2_adc) * 1000.0;

  Serial.printf("ADS;A0=%d;A1=%d;\n", a0, a1);
}

// ====================== COMMAND PARSER ======================
void processCommand(String line)
{
  line.trim();
  if (line.length() == 0) return;

  String up = line;
  up.toUpperCase();

  Serial.printf("CMD: %s\n", line.c_str());

  if (up == "INFO") 
  {
    Serial.println("B16M;FW=1.0;");   // tăng version vì thêm lệnh ADS riêng
    return;
  }

  if (up == "READ")   { handleReadCommand(); return; }
  if (up == "ADS")    { handleAdsCommand(); return; }

  // OLED
  if (up.startsWith("OL1 ")) { oledSetLine(1, line.substring(4)); return; }
  if (up.startsWith("OL2 ")) { oledSetLine(2, line.substring(4)); return; }

  // SIO
  if (up.startsWith("SIO"))
  {
    int idx = up.substring(3, 4).toInt();
    String rest = up.substring(4); rest.trim();

    if      (rest == "ON")  sioWrite(idx, true);
    else if (rest == "OFF") sioWrite(idx, false);
    else Serial.println("! Syntax: SIO1 ON / OFF");

    return;
  }

  // Relay / FET
  if (up.startsWith("R"))
  {
    int p = 1;
    while (p < up.length() && isDigit(up.charAt(p))) p++;
    int rNum = up.substring(1, p).toInt();

    String rest = up.substring(p); rest.trim();

    if      (rest == "ON")  fetWriteChannel(rNum, true);
    else if (rest == "OFF") fetWriteChannel(rNum, false);
    else Serial.println("! Syntax: R1 ON / OFF");

    return;
  }

  if (up == "HELP") { printHelp(); return; }

  Serial.println("! Unknown command. Type HELP");
}

void handleSerial()
{
  static String line = "";

  while (Serial.available())
  {
    char c = Serial.read();

    if (c == '\r' || c == '\n')
    {
      if (line.length())
      {
        processCommand(line);
        line = "";
      }
    }
    else
    {
      if (line.length() < 100) line += c;
    }
  }
}

// ====================== SETUP ======================
void setup()
{
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== B16M Controller ===");

  // I2C
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  // PCF8575 IN
  if (!pcf_in.begin())  Serial.println("PCF8575 IN FAIL");
  else                  Serial.println("PCF8575 IN OK");

  // PCF8575 OUT
  if (!pcf_out.begin()) Serial.println("PCF8575 OUT FAIL");
  else                  Serial.println("PCF8575 OUT OK");

  // ADS1115
  if (!ads.begin(0x48)) Serial.println("ADS1115 FAIL");
  else
  {
    Serial.println("ADS1115 OK");
    ads.setGain(GAIN_TWOTHIRDS);
  }

  // OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, I2C_ADDR_SSD1306))
    Serial.println("SSD1306 FAIL");
  else
  {
    Serial.println("SSD1306 OK");
    oledLine1 = "B16M READY";
    oledLine2 = "Wait API";
    oledUpdate();
  }

  // STATUS LED
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);

  // OFF tất cả FET
  fetWriteAll(false);

  // SIO setup
  sioInit();

  printHelp();
  Serial.println("Ready.\n");
}

void loop()
{
  static uint32_t lastBlink = 0;

  if (millis() - lastBlink > 500)
  {
    lastBlink = millis();
    digitalWrite(STATUS_LED_PIN, !digitalRead(STATUS_LED_PIN));
  }

  handleSerial();
}
