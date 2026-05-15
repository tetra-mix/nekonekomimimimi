#include <Arduino.h>
#include <ArduinoOSCWiFi.h>
#include <WiFi.h>

#define ESP_WM_LITE_DEBUG_OUTPUT Serial
#define _ESP_WM_LITE_LOGLEVEL_ 2
// The board pins used for the motors overlap typical status LED defaults.
#define USE_LED_BUILTIN false
// Accept a single Wi-Fi credential pair in the config portal.
#define REQUIRE_ONE_SET_SSID_PW true
#define USE_DYNAMIC_PARAMETERS true

#include <ctype.h>
#include <string.h>

#include <ESP_WiFiManager_Lite.h>
#include "motor_control.h"
#include "osc_router.h"

bool LOAD_DEFAULT_CONFIG_DATA = false;

ESP_WM_LITE_Configuration defaultConfig = {
  "ESP32",
  {
    {"", ""},
    {"", ""}
  },
  "hard-osc",
  0
};

uint32_t getChipID() {
  uint64_t chipId64 = 0;

  for (int i = 0; i < 6; ++i) {
    chipId64 |= (((uint64_t)ESP.getEfuseMac() >> (40 - (i * 8))) & 0xff) << (i * 8);
  }

  return static_cast<uint32_t>(chipId64 & 0xFFFFFF);
}

uint32_t getChipOUI() {
  uint64_t chipId64 = 0;

  for (int i = 0; i < 6; ++i) {
    chipId64 |= (((uint64_t)ESP.getEfuseMac() >> (40 - (i * 8))) & 0xff) << (i * 8);
  }

  return static_cast<uint32_t>(chipId64 >> 24);
}

constexpr size_t kOscSegmentMaxLen = 15;
constexpr size_t kIpAddressMaxLen = 15;

char oscRouteSegment[kOscSegmentMaxLen + 1] = "ear";
char staStaticIp[kIpAddressMaxLen + 1] = "192.168.1.25";
char staGateway[kIpAddressMaxLen + 1] = "192.168.1.1";
char staSubnetMask[kIpAddressMaxLen + 1] = "255.255.255.0";

MenuItem myMenuItems[] = {
  {"osc", "OSC Segment", oscRouteSegment, kOscSegmentMaxLen},
  {"ip", "Static IP", staStaticIp, kIpAddressMaxLen},
  {"gw", "Gateway", staGateway, kIpAddressMaxLen},
  {"sn", "Subnet Mask", staSubnetMask, kIpAddressMaxLen},
};

uint16_t NUM_MENU_ITEMS = sizeof(myMenuItems) / sizeof(MenuItem);

namespace {

constexpr int kOscRecvPort = 9001;
constexpr char kHostName[] = "hard-osc";
constexpr char kConfigPortalSsid[] = "hard-osc-setup";
constexpr char kConfigPortalPassword[] = "password";
constexpr char kDefaultOscSegment[] = "ear";

char activeOscRouteSegment[kOscSegmentMaxLen + 1] = "";

ESP_WiFiManager_Lite* wifiManager = nullptr;
bool lastConfigMode = false;
bool oscRoutesSubscribed = false;

bool isSegmentChar(char c) {
  return isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-';
}

bool isSpaceChar(char c) {
  return isspace(static_cast<unsigned char>(c)) != 0;
}

void trimAsciiWhitespace(char* value) {
  size_t start = 0;
  const size_t len = strlen(value);

  while (value[start] != '\0' && isSpaceChar(value[start])) {
    ++start;
  }

  size_t end = len;
  while (end > start && isSpaceChar(value[end - 1])) {
    --end;
  }

  if (start > 0) {
    memmove(value, value + start, end - start);
  }

  value[end - start] = '\0';
}

void sanitizeOscRouteSegment() {
  char sanitized[kOscSegmentMaxLen + 1] = {};
  size_t writeIndex = 0;

  for (size_t readIndex = 0; oscRouteSegment[readIndex] != '\0' && writeIndex < kOscSegmentMaxLen; ++readIndex) {
    const char c = oscRouteSegment[readIndex];
    if (isSegmentChar(c)) {
      sanitized[writeIndex++] = c;
    }
  }

  if (writeIndex == 0) {
    strncpy(oscRouteSegment, kDefaultOscSegment, sizeof(oscRouteSegment) - 1);
    oscRouteSegment[sizeof(oscRouteSegment) - 1] = '\0';
    return;
  }

  sanitized[writeIndex] = '\0';
  strncpy(oscRouteSegment, sanitized, sizeof(oscRouteSegment) - 1);
  oscRouteSegment[sizeof(oscRouteSegment) - 1] = '\0';
}

bool parseConfiguredIpAddress(char* value, IPAddress& parsed) {
  trimAsciiWhitespace(value);
  if (value[0] == '\0') {
    return false;
  }

  return parsed.fromString(value);
}

void applyStaStaticIpConfig() {
  IPAddress ip;
  if (!parseConfiguredIpAddress(staStaticIp, ip)) {
    if (staStaticIp[0] != '\0') {
      Serial.printf("[wifi] invalid static IP '%s', using DHCP\n", staStaticIp);
    }
    return;
  }

  IPAddress gateway;
  if (!parseConfiguredIpAddress(staGateway, gateway)) {
    Serial.printf("[wifi] invalid gateway '%s', using DHCP\n", staGateway);
    return;
  }

  IPAddress subnetMask;
  if (!parseConfiguredIpAddress(staSubnetMask, subnetMask)) {
    Serial.printf("[wifi] invalid subnet mask '%s', using DHCP\n", staSubnetMask);
    return;
  }

  wifiManager->setSTAStaticIPConfig(ip, gateway, subnetMask);
  Serial.printf("[wifi] static IP configured: %s (gw %s, mask %s)\n",
                staStaticIp, staGateway, staSubnetMask);
}

void ensureOscRoutesSubscribed() {
  if (wifiManager->isConfigMode() || WiFi.status() != WL_CONNECTED) {
    return;
  }

  sanitizeOscRouteSegment();

  if (!oscRoutesSubscribed) {
    subscribeOscRoutes(kOscRecvPort, oscRouteSegment);
    strncpy(activeOscRouteSegment, oscRouteSegment, sizeof(activeOscRouteSegment) - 1);
    activeOscRouteSegment[sizeof(activeOscRouteSegment) - 1] = '\0';
    oscRoutesSubscribed = true;

    Serial.printf("[osc] listening on UDP %d\n", kOscRecvPort);
    Serial.printf("[osc] routes: /avatar/parameters/%s/1..7, /avatar/parameters/%s/left, /avatar/parameters/%s/right, /avatar/parameters/%s/all, /avatar/parameters/%s/stop\n",
                  oscRouteSegment, oscRouteSegment, oscRouteSegment, oscRouteSegment, oscRouteSegment);
    return;
  }

  if (strcmp(activeOscRouteSegment, oscRouteSegment) != 0) {
    Serial.printf("[osc] route segment changed from '%s' to '%s', restarting...\n",
                  activeOscRouteSegment, oscRouteSegment);
    delay(200);
    ESP.restart();
  }
}

void setupWiFiManager() {
  wifiManager = new ESP_WiFiManager_Lite();
  wifiManager->setConfigPortal(kConfigPortalSsid, kConfigPortalPassword);
  wifiManager->setConfigPortalChannel(0);
  wifiManager->getBoardName();
  applyStaStaticIpConfig();
  wifiManager->begin(kHostName);

  sanitizeOscRouteSegment();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("[wifi] connected, STA IP: ");
    Serial.println(WiFi.localIP());
  } else if (wifiManager->isConfigMode()) {
    Serial.print("[wifi] config portal active: ");
    Serial.println(kConfigPortalSsid);
  }
}

void updateWiFiManager() {
  wifiManager->run();

  const bool configMode = wifiManager->isConfigMode();
  if (configMode != lastConfigMode) {
    lastConfigMode = configMode;

    if (configMode) {
      Serial.print("[wifi] entered config portal: ");
      Serial.println(kConfigPortalSsid);
    } else if (WiFi.status() == WL_CONNECTED) {
      Serial.print("[wifi] connected, STA IP: ");
      Serial.println(WiFi.localIP());
    }
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  initMotors();
  stopAllMotors();

  setupWiFiManager();
  ensureOscRoutesSubscribed();
}

void loop() {
  updateWiFiManager();
  ensureOscRoutesSubscribed();
  OscWiFi.update();
  updateMotorFailsafe();
  delay(0);
}
