#include "icons.h"

#include <algorithm>
#include <cmath>

namespace ui::icons {

namespace {

constexpr float TAU = 6.2831853f;

int16_t px(float value) { return static_cast<int16_t>(std::lround(value)); }

void spoke(Adafruit_GFX& g, int16_t cx, int16_t cy, float length, float angle) {
  g.drawLine(cx, cy, px(cx + length * std::cos(angle)), px(cy + length * std::sin(angle)), ON);
}

}

void snowflake(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t radius, float angleRad) {
  for (int arm = 0; arm < 6; ++arm) {
    const float angle = angleRad + arm * TAU / 6.0f;
    spoke(g, cx, cy, radius, angle);
    const float bx = cx + radius * 0.6f * std::cos(angle);
    const float by = cy + radius * 0.6f * std::sin(angle);
    const float branch = radius * 0.35f;
    spoke(g, px(bx), px(by), branch, angle + 0.8f);
    spoke(g, px(bx), px(by), branch, angle - 0.8f);
  }
}

void fan(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t radius, float angleRad) {
  g.drawCircle(cx, cy, radius, ON);
  for (int blade = 0; blade < 3; ++blade) {
    const float a = angleRad + blade * TAU / 3.0f;
    const float tip = radius - 2;
    g.fillTriangle(cx, cy, px(cx + tip * std::cos(a)), px(cy + tip * std::sin(a)), px(cx + tip * std::cos(a + 0.7f)),
                   px(cy + tip * std::sin(a + 0.7f)), ON);
  }
  g.fillCircle(cx, cy, 2, OFF);
  g.drawCircle(cx, cy, 2, ON);
}

void lock(Adafruit_GFX& g, int16_t x, int16_t y, bool open) {
  const int16_t lift = open ? 4 : 0;
  g.drawRoundRect(x + 2, y - lift, 8, 9, 3, ON);
  g.fillRect(x + 2, y + 4 - lift, 8, 5, OFF);
  if (open) g.drawLine(x + 9, y + 4 - lift, x + 9, y + 2, ON);
  g.fillRoundRect(x, y + 5, 12, 9, 2, ON);
  g.fillRect(x + 5, y + 8, 2, 3, OFF);
}

void padlock(Adafruit_GFX& g, int16_t cx, int16_t bodyTop, int16_t shackleLift) {
  constexpr int16_t BODY_W = 24, BODY_H = 16, SHACKLE_R = 7;
  const int16_t archY = bodyTop - shackleLift;
  g.drawCircleHelper(cx, archY, SHACKLE_R, 1 | 2, ON);
  g.drawCircleHelper(cx, archY, SHACKLE_R - 1, 1 | 2, ON);
  for (int16_t x : {static_cast<int16_t>(cx - SHACKLE_R), static_cast<int16_t>(cx - SHACKLE_R + 1),
                    static_cast<int16_t>(cx + SHACKLE_R - 1), static_cast<int16_t>(cx + SHACKLE_R)}) {
    g.drawFastVLine(x, archY, shackleLift + 1, ON);
  }
  g.fillRoundRect(cx - BODY_W / 2, bodyTop, BODY_W, BODY_H, 3, ON);
  g.fillCircle(cx, bodyTop + 6, 2, OFF);
  g.fillRect(cx - 1, bodyTop + 6, 2, 5, OFF);
}

void thermometer(Adafruit_GFX& g, int16_t x, int16_t y, int16_t height, float fillFraction, float bandLow,
                 float bandHigh) {
  const int16_t tube = height - 8;
  g.drawRoundRect(x, y, 7, tube + 2, 3, ON);
  g.fillCircle(x + 3, y + tube + 3, 5, ON);
  const float clamped = std::clamp(fillFraction, 0.0f, 1.0f);
  const int16_t level = px(tube * clamped);
  g.fillRect(x + 2, y + 1 + tube - level, 3, level + 2, ON);
  for (float mark : {bandLow, bandHigh}) {
    const int16_t my = y + 1 + tube - px(tube * std::clamp(mark, 0.0f, 1.0f));
    g.drawFastHLine(x + 8, my, 4, ON);
  }
}

void wifi(Adafruit_GFX& g, int16_t x, int16_t y, int bars) {
  g.fillCircle(x + 6, y + 9, 1, ON);
  for (int i = 1; i <= 3; ++i) {
    if (i > bars) break;
    g.drawCircleHelper(x + 6, y + 9, 3 * i, 1 | 2, ON);
  }
}

void cloud(Adafruit_GFX& g, int16_t x, int16_t y, bool ok) {
  g.fillCircle(x + 4, y + 6, 3, ON);
  g.fillCircle(x + 8, y + 4, 4, ON);
  g.fillCircle(x + 12, y + 6, 3, ON);
  g.fillRect(x + 4, y + 6, 9, 4, ON);
  if (!ok) g.drawLine(x + 2, y + 10, x + 14, y, OFF);
}

void plane(Adafruit_GFX& g, int16_t x, int16_t y) {
  g.fillTriangle(x, y + 5, x + 12, y, x + 6, y + 10, ON);
  g.drawLine(x + 4, y + 6, x + 12, y, OFF);
}

void warning(Adafruit_GFX& g, int16_t cx, int16_t y, int16_t size, uint16_t color) {
  g.fillTriangle(cx, y, cx - size / 2, y + size, cx + size / 2, y + size, color);
  const uint16_t mark = color == ON ? OFF : ON;
  g.fillRect(cx - 1, y + size / 3, 2, size / 3, mark);
  g.fillRect(cx - 1, y + size - size / 5, 2, 2, mark);
}

void check(Adafruit_GFX& g, int16_t x, int16_t y, int16_t size) {
  g.drawLine(x, y + size / 2, x + size / 3, y + size, ON);
  g.drawLine(x + size / 3, y + size, x + size, y, ON);
  g.drawLine(x + 1, y + size / 2, x + size / 3 + 1, y + size, ON);
  g.drawLine(x + size / 3 + 1, y + size, x + size + 1, y, ON);
}

void cross(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t size) {
  for (int16_t offset = -1; offset <= 1; ++offset) {
    g.drawLine(cx - size + offset, cy - size, cx + size + offset, cy + size, ON);
    g.drawLine(cx + size + offset, cy - size, cx - size + offset, cy + size, ON);
  }
}

void box(Adafruit_GFX& g, int16_t x, int16_t y, int16_t w, int16_t h, int percent) {
  g.drawRect(x, y, w, h, ON);
  g.drawLine(x, y, x + 3, y - 3, ON);
  g.drawLine(x + w - 1, y, x + w + 2, y - 3, ON);
  g.drawLine(x + 3, y - 3, x + w + 2, y - 3, ON);
  const int16_t level = px((h - 2) * std::clamp(percent, 0, 100) / 100.0f);
  g.fillRect(x + 1, y + h - 1 - level, w - 2, level, ON);
}

void drop(Adafruit_GFX& g, int16_t cx, int16_t cy) {
  g.fillCircle(cx, cy + 2, 3, ON);
  g.fillTriangle(cx - 3, cy + 1, cx + 3, cy + 1, cx, cy - 4, ON);
}

void trendArrow(Adafruit_GFX& g, int16_t x, int16_t y, float slope) {
  if (std::fabs(slope) < 0.02f) {
    g.drawFastHLine(x, y + 4, 8, ON);
    g.fillTriangle(x + 8, y + 1, x + 8, y + 7, x + 11, y + 4, ON);
    return;
  }
  if (slope > 0) {
    g.drawLine(x, y + 8, x + 8, y, ON);
    g.fillTriangle(x + 9, y - 1, x + 4, y, x + 9, y + 5, ON);
  } else {
    g.drawLine(x, y, x + 8, y + 8, ON);
    g.fillTriangle(x + 9, y + 9, x + 4, y + 8, x + 9, y + 3, ON);
  }
}

void progressBar(Adafruit_GFX& g, int16_t x, int16_t y, int16_t w, int16_t h, float fraction) {
  g.drawRoundRect(x, y, w, h, 2, ON);
  const int16_t inner = px((w - 4) * std::clamp(fraction, 0.0f, 1.0f));
  if (inner > 0) g.fillRect(x + 2, y + 2, inner, h - 4, ON);
}

void ring(Adafruit_GFX& g, int16_t cx, int16_t cy, int16_t radius, float fraction) {
  const int steps = 48;
  const int lit = px(steps * std::clamp(fraction, 0.0f, 1.0f));
  for (int i = 0; i < lit; ++i) {
    const float a = -TAU / 4.0f + i * TAU / steps;
    for (int16_t r = radius - 2; r <= radius; ++r) {
      g.drawPixel(px(cx + r * std::cos(a)), px(cy + r * std::sin(a)), ON);
    }
  }
}

void phone(Adafruit_GFX& g, int16_t x, int16_t y) {
  g.drawRoundRect(x, y, 10, 16, 2, ON);
  g.drawFastHLine(x + 3, y + 13, 4, ON);
}

void card(Adafruit_GFX& g, int16_t x, int16_t y) {
  g.drawRoundRect(x, y, 18, 12, 2, ON);
  g.fillRect(x + 3, y + 3, 5, 4, ON);
  g.drawFastHLine(x + 10, y + 4, 5, ON);
  g.drawFastHLine(x + 10, y + 7, 5, ON);
}

}
