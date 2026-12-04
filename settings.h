#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "wifi_config.h"

static const uint8_t  SETTINGS_MAX_HOST_CHARS     = 63;
static const uint8_t  SETTINGS_MAX_CREDENTIAL_CHARS = 64;
static const uint8_t  SETTINGS_MAX_TOPIC_CHARS    = 128;
static const uint16_t SETTINGS_MIN_PORT           = 1;
static const uint16_t SETTINGS_MAX_PORT           = 65535;
static const uint8_t  BRIGHTNESS_MIN              = 0;
static const uint8_t  BRIGHTNESS_MAX              = 15;
static const uint8_t  BRIGHTNESS_DEFAULT          = 1;
static constexpr char MQTT_DEFAULT_STATUS_TOPIC[] = "wopr/status";

struct MqttSettings {
  bool     enabled = false;
  String   host;
  uint16_t port = MQTT_DEFAULT_PORT;
  String   user;
  String   password;
  String   topic;
  String   statusTopic;
};

// Persists device settings in NVS; MQTT defaults come from wifi_config.h.
class SettingsStore {
 public:
  uint8_t loadBrightness() {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);
    uint8_t value = prefs.getUChar("bright", BRIGHTNESS_DEFAULT);
    prefs.end();
    return min<uint8_t>(value, BRIGHTNESS_MAX);
  }

  void saveBrightness(uint8_t value) {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);
    prefs.putUChar("bright", value);
    prefs.end();
  }

  MqttSettings load() {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);

    MqttSettings s;
    s.enabled  = prefs.getBool("enabled", MQTT_DEFAULT_HOST[0] != '\0');
    s.host     = prefs.getString("host", MQTT_DEFAULT_HOST);
    s.port     = prefs.getUShort("port", MQTT_DEFAULT_PORT);
    s.user     = prefs.getString("user", MQTT_DEFAULT_USER);
    s.password = prefs.getString("pass", MQTT_DEFAULT_PASSWORD);
    s.topic    = prefs.getString("topic", MQTT_DEFAULT_TOPIC);
    s.statusTopic = prefs.getString("stopic", MQTT_DEFAULT_STATUS_TOPIC);
    prefs.end();
    return s;
  }

  void save(const MqttSettings& s) {
    Preferences prefs;
    prefs.begin(NAMESPACE, false);
    prefs.putBool("enabled", s.enabled);
    prefs.putString("host", s.host);
    prefs.putUShort("port", s.port);
    prefs.putString("user", s.user);
    prefs.putString("pass", s.password);
    prefs.putString("topic", s.topic);
    prefs.putString("stopic", s.statusTopic);
    prefs.end();
  }

 private:
  static constexpr const char* NAMESPACE = "wopr";
};
