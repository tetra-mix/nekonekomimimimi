#include "osc_router.h"

#include <ArduinoOSCWiFi.h>
#include <stdio.h>
#include <string.h>

#include "motor_control.h"

namespace {

constexpr char kOscPathPrefix[] = "/avatar/parameters";
// Ear1..Ear7 (per-motor) + EarLeft + EarRight + EarAll + EarStop.
constexpr size_t kOscRouteCount = kMotorCount + 4;

char subscribedRoutes[kOscRouteCount][64];

void buildOscRoute(char *buffer, size_t bufferSize, const char *name) {
  snprintf(buffer, bufferSize, "%s/%s", kOscPathPrefix, name);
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

bool isKnownRoute(const char *address) {
  for (size_t i = 0; i < kOscRouteCount; ++i) {
    if (strcmp(subscribedRoutes[i], address) == 0) {
      return true;
    }
  }
  return false;
}

void handleAnyMessage(const OscMessage &message) {
  const char *address = message.address().c_str();
  if (isKnownRoute(address)) {
    return;
  }

  Serial.printf("[osc] other command: %s (%u args)\n",
                address, static_cast<unsigned>(message.size()));
}

}  // namespace

void subscribeOscRoutes(int port) {
  size_t routeIndex = 0;

  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear1");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(0, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear2");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(1, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear3");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(2, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear4");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(3, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear5");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(4, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear6");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(5, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "Ear7");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], [](const OscMessage &m) { handleMotorMessage(6, m); });
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "EarLeft");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], handleMotorLeftMessage);
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "EarRight");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], handleMotorRightMessage);
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "EarAll");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex++], handleMotorAllMessage);
  buildOscRoute(subscribedRoutes[routeIndex], sizeof(subscribedRoutes[routeIndex]), "EarStop");
  OscWiFi.subscribe(port, subscribedRoutes[routeIndex], handleMotorStopMessage);

  // Catch-all: log any OSC message that does not match a known motor route.
  // "//" is the super-wildcard that matches any address across path levels.
  OscWiFi.subscribe(port, "//", handleAnyMessage);
}
