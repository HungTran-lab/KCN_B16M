#pragma once
#include <Arduino.h>
#include <Wire.h>

// PCF8575: 16-bit quasi-bidirectional I/O expander over I2C
// - pinMode(pin, INPUT/OUTPUT)
// - digitalRead(pin)
// - digitalWrite(pin, 0/1)
// Lưu ý: PCF8575 luôn đọc/ghi 2 byte: LOW byte (P07..P00) rồi HIGH byte (P17..P10)

class PCF8575Lite {
public:
  explicit PCF8575Lite(uint8_t addr = 0x20, TwoWire &wire = Wire)
  : _addr(addr), _wire(wire) {}

  // Gợi ý: bỏ _wire.begin() đi, để user tự Wire.begin(sda, scl) trong setup()
  bool begin() {
    uint16_t v;
    if (!readPort(v)) return false;
    _dirMask  = 0xFFFF;      // mặc định input hết
    _outCache = 0xFFFF;      // ghi 1 để nhả về input
    return writePort(_outCache);
  }

  void pinMode(uint8_t pin, uint8_t mode) {
    if (pin > 15) return;
    if (mode == OUTPUT) {
      _dirMask &= ~(1u << pin);        // 0 = output
      // KHÔNG ép mức tại đây; dùng digitalWrite để set mức
    } else {
      _dirMask |=  (1u << pin);        // 1 = input
      _outCache |= (1u << pin);        // ghi 1 để nhả về input (pull-up nội)
      writePort(_outCache);
    }
  }

  void digitalWrite(uint8_t pin, uint8_t value) {
    if (pin > 15) return;
    // nếu đang là input, ép tạm sang output cho phép ghi
    if (_dirMask & (1u << pin)) {
      _dirMask &= ~(1u << pin);
    }
    if (value) _outCache |=  (1u << pin);
    else       _outCache &= ~(1u << pin);
    writePort(_outCache);
  }

  int digitalRead(uint8_t pin) {
    if (pin > 15) return 0;
    uint16_t v;
    if (!readPort(v)) return 0;
    if (_dirMask & (1u << pin)) {
      return (v >> pin) & 0x1;         // input: đọc thực tế
    } else {
      return (_outCache >> pin) & 0x1; // output: trả mức đã set
    }
  }

  // Đọc/ghi toàn cổng (16 bit)
  bool writePort(uint16_t value) {
    _wire.beginTransmission(_addr);
    uint8_t lo = value & 0xFF;
    uint8_t hi = (value >> 8) & 0xFF;
    _wire.write(lo);                   // thứ tự: LOW byte trước
    _wire.write(hi);                   // rồi HIGH byte
    if (_wire.endTransmission() != 0) return false;
    _outCache = value;
    return true;
  }

  bool readPort(uint16_t &value) {
    if (_wire.requestFrom((int)_addr, 2) != 2) return false;
    uint8_t lo = _wire.read();         // thiết bị trả LOW trước
    uint8_t hi = _wire.read();
    value = (uint16_t)lo | ((uint16_t)hi << 8);
    _inCache = value;
    return true;
  }

private:
  uint8_t  _addr;
  TwoWire &_wire;
  uint16_t _dirMask  = 0xFFFF; // 1=input, 0=output
  uint16_t _outCache = 0xFFFF;
  uint16_t _inCache  = 0xFFFF;
};
