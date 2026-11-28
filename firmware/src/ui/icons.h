#pragma once

#include <Adafruit_GFX.h>

#include <cstdint>

namespace ui::icons {

constexpr uint16_t ON = 1;
constexpr uint16_t OFF = 0;
constexpr char DEGREE = static_cast<char>(248);

void snowflake(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t radius, float angleRad);
void fan(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t radius, float angleRad);
void lock(Adafruit_GFX& g, int16_t x, int16_t y, bool open);
void padlock(Adafruit_GFX& g, int16_t cx, int16_t bodyTop, int16_t shackleLift);
void thermometer(Adafruit_GFX& g, int16_t x, int16_t y, int16_t height, float fillFraction, float bandLow,
                 float bandHigh);
void wifi(Adafruit_GFX& g, int16_t x, int16_t y, int bars);
void cloud(Adafruit_GFX& g, int16_t x, int16_t y, bool ok);
void plane(Adafruit_GFX& g, int16_t x, int16_t y);
void warning(Adafruit_GFX& g, int16_t cx, int16_t y, int16_t size, uint16_t color);
void check(Adafruit_GFX& g, int16_t x, int16_t y, int16_t size);
void cross(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t size);
void box(Adafruit_GFX& g, int16_t x, int16_t y, int16_t w, int16_t h, int percent);
void drop(Adafruit_GFX& g, int16_t cx, int16_t cy);
void trendArrow(Adafruit_GFX& g, int16_t x, int16_t y, float slope);
void progressBar(Adafruit_GFX& g, int16_t x, int16_t y, int16_t w, int16_t h, float fraction);
void ring(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t radius, float fraction);
void phone(Adafruit_GFX& g, int16_t x, int16_t y);
void card(Adafruit_GFX& g, int16_t x, int16_t y);

}
