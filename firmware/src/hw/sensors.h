#pragma once

#include <DHT.h>
#include <DallasTemperature.h>
#include <MFRC522.h>
#include <OneWire.h>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace hw {

class InsideProbe {
 public:
  explicit InsideProbe(uint8_t pin);
  bool begin();
  std::optional<float> readAndRequestNext();
  std::optional<float> readBlocking();

 private:
  static std::optional<float> validated(float celsius);

  OneWire bus_;
  DallasTemperature sensor_;
};

struct AmbientSample {
  std::optional<float> temperatureC;
  std::optional<float> humidityPct;
};

class AmbientSensor {
 public:
  explicit AmbientSensor(uint8_t pin);
  void begin();
  AmbientSample read();

 private:
  DHT dht_;
};

class UltrasonicSensor {
 public:
  UltrasonicSensor(uint8_t trigPin, uint8_t echoPin, uint32_t timeoutUs);
  void begin();
  std::optional<float> measureCm();

 private:
  uint8_t trigPin_;
  uint8_t echoPin_;
  uint32_t timeoutUs_;
};

class LidSwitch {
 public:
  LidSwitch(uint8_t pin, bool openWhenHigh);
  void begin();
  bool isOpen() const;
  int rawLevel() const;

 private:
  uint8_t pin_;
  bool openWhenHigh_;
};

constexpr size_t CARD_UID_SIZE = 21;

class CardReader {
 public:
  CardReader(uint8_t ssPin, uint8_t rstPin, uint8_t sckPin, uint8_t misoPin, uint8_t mosiPin);
  uint8_t begin();
  uint8_t chipVersion();
  bool poll(char* uid, size_t capacity);
  static bool isChipVersionValid(uint8_t version) { return version != 0x00 && version != 0xFF; }

 private:
  MFRC522 reader_;
  uint8_t sckPin_;
  uint8_t misoPin_;
  uint8_t mosiPin_;
  uint8_t ssPin_;
};

}
