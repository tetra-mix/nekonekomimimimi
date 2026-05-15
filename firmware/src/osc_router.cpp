#include "osc_router.h"

#include <ArduinoOSCWiFi.h>
#include <stdio.h>

#include "motor_control.h"

namespace {

constexpr char kOscPathPrefix[] = "/avatar/parameters";
constexpr size_t kOscRouteCount = kMotorCount + 4;

char subscribedRoutes[kOscRouteCount][64];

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
  size_t routeIndex = 0;

  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "1");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(0, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "2");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(1, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "3");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(2, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "4");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(3, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "5");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(4, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "6");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(5, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "7");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(6, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "left");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], handleMotorLeftMessage);
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "right");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], handleMotorRightMessage);
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "all");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], handleMotorAllMessage);
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), segment, "stop");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex], handleMotorStopMessage);
}
