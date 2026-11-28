#pragma once

#include <Adafruit_SSD1306.h>

#include <cstdint>

namespace hw {

class OledDisplay {
 public:
  OledDisplay(uint8_t sdaPin, uint8_t sclPin);
  uint8_t begin();
  bool ready() const { return address_ != 0; }
  void drawStatus(const char* headline, const char* line2, const char* line3, const char* line4);
  void drawMessage(const char* line1, const char* line2);
  void fill();
  Adafruit_GFX& canvas() { return oled_; }
  void clear();
  void present();
  static constexpr int16_t WIDTH = 128;
  static constexpr int16_t HEIGHT = 64;

 private:
  void printLine(int16_t y, const char* text, uint8_t maxChars);

  uint8_t sdaPin_;
  uint8_t sclPin_;
  Adafruit_SSD1306 oled_;
  uint8_t address_ = 0;
};

}
