#pragma once

#include <PubSubClient.h>

// Home Assistant MQTT Discovery: announces the health JSON fields as sensors
// grouped under one device, with retained online/offline availability.
struct HaSensorSpec {
  const char* key;
  const char* name;
  const char* field;
  const char* deviceClass;
  const char* unit;
  const char* stateClass;
};

static const char HA_DISCOVERY_PREFIX[] = "homeassistant";

static const HaSensorSpec HA_SENSORS[] = {
    {"uptime", "Uptime", "uptime_s", "duration", "s", "total_increasing"},
    {"temperature", "Core temperature", "temp_c", "temperature", "\xC2\xB0""C", "measurement"},
    {"free_heap", "Free heap", "free_heap", "data_size", "B", "measurement"},
    {"min_free_heap", "Minimum free heap", "min_free_heap", "data_size", "B", "measurement"},
    {"task_stack_free", "Network task stack free", "task_stack_free", "data_size", "B", "measurement"},
    {"rssi", "Wi-Fi signal", "rssi", "signal_strength", "dBm", "measurement"},
    {"reset_reason", "Last reset reason", "reset_reason", nullptr, nullptr, nullptr},
};

class HaDiscovery {
 public:
  static String availabilityTopic(const String& statusTopic) {
    return statusTopic + "/availability";
  }

  static const char* onlinePayload() { return "online"; }
  static const char* offlinePayload() { return "offline"; }

  // Best effort: returns false if any message could not be published.
  static bool publishAll(PubSubClient& client, const String& deviceId, const String& statusTopic) {
    String availability = availabilityTopic(statusTopic);
    bool ok = client.publish(availability.c_str(), onlinePayload(), true);
    for (const HaSensorSpec& sensor : HA_SENSORS) {
      String topic = String(HA_DISCOVERY_PREFIX) + "/sensor/" + deviceId + "/" + sensor.key + "/config";
      ok = client.publish(topic.c_str(), configPayload(sensor, deviceId, statusTopic, availability).c_str(), true) && ok;
    }
    return ok;
  }

 private:
  static String configPayload(const HaSensorSpec& s, const String& deviceId, const String& statusTopic,
                              const String& availability) {
    String json = "{";
    json += "\"name\":\"" + escape(s.name) + "\"";
    json += ",\"unique_id\":\"" + deviceId + "_" + s.key + "\"";
    json += ",\"state_topic\":\"" + escape(statusTopic) + "\"";
    json += ",\"value_template\":\"{{ value_json." + String(s.field) + " }}\"";
    json += ",\"availability_topic\":\"" + escape(availability) + "\"";
    if (s.deviceClass != nullptr) json += ",\"device_class\":\"" + String(s.deviceClass) + "\"";
    if (s.unit != nullptr) json += ",\"unit_of_measurement\":\"" + String(s.unit) + "\"";
    if (s.stateClass != nullptr) json += ",\"state_class\":\"" + String(s.stateClass) + "\"";
    json += ",\"entity_category\":\"diagnostic\"";
    json += ",\"device\":{\"identifiers\":[\"" + deviceId + "\"],\"name\":\"WOPR\","
            "\"manufacturer\":\"DIY\",\"model\":\"ESP32-C3 SuperMini\"}";
    json += "}";
    return json;
  }

  static String escape(const String& in) {
    String out;
    out.reserve(in.length());
    for (size_t i = 0; i < in.length(); i++) {
      char c = in[i];
      if (c == '"' || c == '\\') {
        out += '\\';
        out += c;
      } else if ((uint8_t)c >= ' ') {
        out += c;
      }
    }
    return out;
  }
};
