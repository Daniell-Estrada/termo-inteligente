#include "oled_display.h"

#include <Wire.h>

#include <cstring>

namespace hw {

namespace {
constexpr int16_t WIDTH_PX = 128;
constexpr int16_t HEIGHT_PX = 64;
constexpr uint8_t CANDIDATE_ADDRESSES[] = {0x3C, 0x3D};
constexpr uint8_t SMALL_LINE_CHARS = 21;
constexpr uint8_t LARGE_LINE_CHARS = 10;
constexpr int16_t LINE2_Y = 24;
constexpr int16_t LINE3_Y = 38;
constexpr int16_t LINE4_Y = 52;
constexpr int16_t MESSAGE_LINE1_Y = 20;
constexpr int16_t MESSAGE_LINE2_Y = 36;
constexpr uint32_t I2C_FAST_HZ = 400000;
}

OledDisplay::OledDisplay(uint8_t sdaPin, uint8_t sclPin)
    : sdaPin_(sdaPin), sclPin_(sclPin), oled_(WIDTH_PX, HEIGHT_PX, &Wire, -1) {}

uint8_t OledDisplay::begin() {
  Wire.begin(sdaPin_, sclPin_);
  for (uint8_t address : CANDIDATE_ADDRESSES) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0 && oled_.begin(SSD1306_SWITCHCAPVCC, address)) {
      address_ = address;
      Wire.setClock(I2C_FAST_HZ);
      oled_.cp437(true);
      return address_;
    }
  }
  return 0;
}

void OledDisplay::printLine(int16_t y, const char* text, uint8_t maxChars) {
  char clipped[SMALL_LINE_CHARS + 1];
  std::strncpy(clipped, text, maxChars);
  clipped[maxChars] = '\0';
  oled_.setCursor(0, y);
  oled_.print(clipped);
}

void OledDisplay::drawStatus(const char* headline, const char* line2, const char* line3, const char* line4) {
  if (!ready()) return;
  oled_.clearDisplay();
  oled_.setTextColor(SSD1306_WHITE);
  oled_.setTextSize(2);
  printLine(0, headline, LARGE_LINE_CHARS);
  oled_.setTextSize(1);
  printLine(LINE2_Y, line2, SMALL_LINE_CHARS);
  printLine(LINE3_Y, line3, SMALL_LINE_CHARS);
  printLine(LINE4_Y, line4, SMALL_LINE_CHARS);
  oled_.display();
}

void OledDisplay::drawMessage(const char* line1, const char* line2) {
  if (!ready()) return;
  oled_.clearDisplay();
  oled_.setTextColor(SSD1306_WHITE);
  oled_.setTextSize(1);
  printLine(MESSAGE_LINE1_Y, line1, SMALL_LINE_CHARS);
  printLine(MESSAGE_LINE2_Y, line2, SMALL_LINE_CHARS);
  oled_.display();
}

void OledDisplay::clear() {
  oled_.clearDisplay();
  oled_.setTextColor(SSD1306_WHITE);
  oled_.setTextSize(1);
  oled_.setTextWrap(false);
}

void OledDisplay::present() {
  if (ready()) oled_.display();
}

void OledDisplay::fill() {
  if (!ready()) return;
  oled_.fillRect(0, 0, WIDTH_PX, HEIGHT_PX, SSD1306_WHITE);
  oled_.display();
}

}
