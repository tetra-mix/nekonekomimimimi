#include <Arduino.h>

namespace {
constexpr uint8_t kMotorPins[] = {D0, D1, D2, D3, D10, D9, D8};
constexpr uint8_t kMotorGpios[] = {2, 3, 4, 5, 10, 9, 8};
constexpr size_t kMotorCount = sizeof(kMotorPins) / sizeof(kMotorPins[0]);
constexpr bool kActiveLow = false;
constexpr unsigned long kOnMs = 1000;
constexpr unsigned long kOffMs = 500;

void setMotorEnabled(size_t index, bool enabled) {
  const uint8_t level = enabled
                            ? (kActiveLow ? LOW : HIGH)
                            : (kActiveLow ? HIGH : LOW);
  digitalWrite(kMotorPins[index], level);
}

void setAllMotorsEnabled(bool enabled) {
  for (size_t i = 0; i < kMotorCount; ++i) {
    setMotorEnabled(i, enabled);
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);

  for (size_t i = 0; i < kMotorCount; ++i) {
    pinMode(kMotorPins[i], OUTPUT);
  }
  setAllMotorsEnabled(false);

  Serial.println("Motor sequential test start");
}

void loop() {
  for (size_t i = 0; i < kMotorCount; ++i) {
    Serial.printf("ch%u ON  (D%u/GPIO%u)\n",
                  static_cast<unsigned>(i + 1),
                  static_cast<unsigned>(kMotorPins[i]),
                  static_cast<unsigned>(kMotorGpios[i]));
    setMotorEnabled(i, true);
    delay(kOnMs);

    Serial.printf("ch%u OFF\n", static_cast<unsigned>(i + 1));
    setMotorEnabled(i, false);
    delay(kOffMs);
  }

  Serial.println("cycle complete");
}
