#include "osc_router.h"

#include <ArduinoOSCWiFi.h>
#include <stdio.h>

#include "motor_control.h"

namespace {

constexpr char kOscPathPrefix[] = "/avatar/parameters";

void buildOscRoute(char *buffer, size_t bufferSize, const char *segment, const char *suffix) {
  snprintf(buffer, bufferSize, "%s/%s/%s", kOscPathPrefix, segment, suffix);
}

void handleMotorMessage(size_t index, const OscMessage &message) {
  markOscReceived();
  const float level = message.size() ? message.arg<float>(0) : 0.0f;
  setMotorLevel(index, level);
}

void handleMotorAllMessage(const OscMessage &message) {
  markOscReceived();
  const float level = message.size() ? message.arg<float>(0) : 0.0f;

  for (size_t i = 0; i < kMotorCount; ++i) {
    setMotorLevel(i, level);
  }
}

void handleMotorLeftMessage(const OscMessage &message) {
  markOscReceived();
  const float level = message.size() ? message.arg<float>(0) : 0.0f;

  for (size_t i = 0; i < 4; ++i) {
    setMotorLevel(i, level);
  }
}

void handleMotorRightMessage(const OscMessage &message) {
  markOscReceived();
  const float level = message.size() ? message.arg<float>(0) : 0.0f;

  for (size_t i = 4; i < kMotorCount; ++i) {
    setMotorLevel(i, level);
  }
}

void handleMotorStopMessage(const OscMessage &) {
  markOscReceived();
  stopAllMotors();
}

}  // namespace

void subscribeOscRoutes(int port, const char *segment) {
  char route[64];

  buildOscRoute(route, sizeof(route), segment, "1");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(0, m); });
  buildOscRoute(route, sizeof(route), segment, "2");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(1, m); });
  buildOscRoute(route, sizeof(route), segment, "3");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(2, m); });
  buildOscRoute(route, sizeof(route), segment, "4");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(3, m); });
  buildOscRoute(route, sizeof(route), segment, "5");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(4, m); });
  buildOscRoute(route, sizeof(route), segment, "6");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(5, m); });
  buildOscRoute(route, sizeof(route), segment, "7");
  OscWiFi.subscribe(port, route, [](const OscMessage &m) { handleMotorMessage(6, m); });
  buildOscRoute(route, sizeof(route), segment, "left");
  OscWiFi.subscribe(port, route, handleMotorLeftMessage);
  buildOscRoute(route, sizeof(route), segment, "right");
  OscWiFi.subscribe(port, route, handleMotorRightMessage);
  buildOscRoute(route, sizeof(route), segment, "all");
  OscWiFi.subscribe(port, route, handleMotorAllMessage);
  buildOscRoute(route, sizeof(route), segment, "stop");
  OscWiFi.subscribe(port, route, handleMotorStopMessage);
}
