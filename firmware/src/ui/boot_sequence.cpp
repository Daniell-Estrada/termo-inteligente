#include "boot_sequence.h"

#include <Arduino.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "icons.h"
#include "melodies.h"
#include "strings_es.h"

namespace ui {

namespace {

namespace s = es::oled;
using icons::ON;

constexpr uint32_t FRAME_MS = 20;
constexpr uint32_t GROW_MS = 700;
constexpr uint32_t SLIDE_MS = 600;
constexpr uint32_t SPLASH_MS = 2100;
constexpr uint32_t ITEM_REVEAL_MS = 160;
constexpr uint32_t SUMMARY_MS = 1500;
constexpr size_t VISIBLE_ROWS = 4;
constexpr int16_t ROW_HEIGHT = 10;
constexpr int8_t PENDING = -1;

float clamp01(float value) { return std::clamp(value, 0.0f, 1.0f); }

float easeOut(float t) { return 1.0f - (1.0f - t) * (1.0f - t); }

}

void BootSequence::startMelody(const thermo::Melody& melody) { player_.play(melody, millis()); }

void BootSequence::serviceBuzzer() { buzzer_.play(player_.toneAt(millis())); }

void BootSequence::splashFrame(uint32_t elapsedMs) {
  Adafruit_GFX& g = display_.canvas();
  display_.clear();
  const float grow = easeOut(clamp01(static_cast<float>(elapsedMs) / GROW_MS));
  const float slide = easeOut(clamp01(static_cast<float>(elapsedMs - std::min(elapsedMs, GROW_MS)) / SLIDE_MS));
  const int16_t flakeX = static_cast<int16_t>(64 - 46 * slide);
  icons::snowflake(g, flakeX, 26, static_cast<int16_t>(4 + 12 * grow), elapsedMs / 260.0f);
  if (elapsedMs > GROW_MS) {
    const int16_t textX = static_cast<int16_t>(128 - 92 * slide);
    g.setTextSize(3);
    g.setCursor(textX, 15);
    g.print(s::SPLASH_TITLE);
  }
  if (elapsedMs > GROW_MS + SLIDE_MS) {
    g.setTextSize(1);
    g.setCursor(4, 50);
    g.print(s::SPLASH_SUBTITLE);
    const int16_t sweep = static_cast<int16_t>((elapsedMs - GROW_MS - SLIDE_MS) / 3) % 160;
    g.drawFastHLine(sweep - 32, 61, 32, ON);
  }
  display_.present();
}

void BootSequence::playSplash() {
  const uint32_t start = millis();
  bool melodyStarted = false;
  for (uint32_t elapsed = 0; elapsed < SPLASH_MS; elapsed = millis() - start) {
    if (!melodyStarted && elapsed >= GROW_MS) {
      startMelody(melodies::BOOT);
      melodyStarted = true;
    }
    splashFrame(elapsed);
    serviceBuzzer();
    delay(FRAME_MS);
  }
  buzzer_.play(0);
}

void BootSequence::drawSelfTest(const SelfTestItem* items, const int8_t* results, size_t count, size_t current) {
  Adafruit_GFX& g = display_.canvas();
  display_.clear();
  g.setCursor(0, 0);
  g.print(s::SELF_TEST_TITLE);
  g.drawFastHLine(0, 9, hw::OledDisplay::WIDTH, ON);
  const size_t first = current >= VISIBLE_ROWS ? current - VISIBLE_ROWS + 1 : 0;
  for (size_t row = 0; row < VISIBLE_ROWS && first + row < count; ++row) {
    const size_t index = first + row;
    const int16_t y = static_cast<int16_t>(12 + row * ROW_HEIGHT);
    g.setCursor(0, y);
    g.print(items[index].label);
    if (results[index] == PENDING) {
      if (index == current) {
        static const char SPINNER[] = {'|', '/', '-', '\\'};
        g.setCursor(116, y);
        g.print(SPINNER[(millis() / 90) % 4]);
      }
      continue;
    }
    if (results[index] == 1) {
      icons::check(g, 114, y, 7);
    } else {
      g.setCursor(114, y);
      g.print(s::SELF_TEST_FAIL);
    }
  }
  const float progress = static_cast<float>(current) / static_cast<float>(count);
  icons::progressBar(g, 0, 55, hw::OledDisplay::WIDTH, 8, progress);
  display_.present();
}

int BootSequence::runSelfTest(const SelfTestItem* items, size_t count) {
  int8_t results[16];
  std::fill(std::begin(results), std::end(results), PENDING);
  const size_t total = std::min(count, sizeof(results));
  int passed = 0;
  for (size_t i = 0; i < total; ++i) {
    drawSelfTest(items, results, total, i);
    const bool ok = items[i].probe();
    results[i] = ok ? 1 : 0;
    passed += ok ? 1 : 0;
    startMelody(ok ? melodies::SELF_TEST_TICK : melodies::SELF_TEST_FAIL);
    const uint32_t revealStart = millis();
    while (millis() - revealStart < ITEM_REVEAL_MS) {
      drawSelfTest(items, results, total, i + 1 < total ? i + 1 : i);
      serviceBuzzer();
      delay(FRAME_MS);
    }
  }
  Adafruit_GFX& g = display_.canvas();
  display_.clear();
  char summary[32];
  std::snprintf(summary, sizeof(summary), s::SELF_TEST_SUMMARY_FORMAT, passed, static_cast<int>(total));
  const bool allOk = passed == static_cast<int>(total);
  if (allOk) {
    icons::check(g, 52, 8, 22);
  } else {
    icons::warning(g, 64, 6, 24, ON);
  }
  g.setCursor(static_cast<int16_t>((128 - std::strlen(summary) * 6) / 2), 44);
  g.print(summary);
  icons::progressBar(g, 0, 55, hw::OledDisplay::WIDTH, 8, 1.0f);
  display_.present();
  startMelody(allOk ? melodies::ACCESS_GRANTED : melodies::SELF_TEST_FAIL);
  const uint32_t summaryStart = millis();
  while (millis() - summaryStart < SUMMARY_MS) {
    serviceBuzzer();
    delay(FRAME_MS);
  }
  buzzer_.play(0);
  return passed;
}

}
