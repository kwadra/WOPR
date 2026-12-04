#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>
#include <esp_timer.h>

// Builds the JSON health snapshot published to the status topic.
// Call from the network task: the stack figure is for the calling task.
class HealthReport {
 public:
  static String toJson() {
    String json = "{";
    json += "\"uptime_s\":" + String((uint32_t)(esp_timer_get_time() / MICROS_PER_SECOND));
    json += ",\"reset_reason\":\"" + String(resetReasonName(esp_reset_reason())) + "\"";
    json += ",\"free_heap\":" + String(ESP.getFreeHeap());
    json += ",\"min_free_heap\":" + String(ESP.getMinFreeHeap());
    json += ",\"temp_c\":" + String(temperatureRead(), 1);
    json += ",\"task_stack_free\":" + String((uint32_t)uxTaskGetStackHighWaterMark(nullptr));
    json += ",\"rssi\":" + String(WiFi.RSSI());
    json += "}";
    return json;
  }

 private:
  static const uint64_t MICROS_PER_SECOND = 1000000ULL;

  static const char* resetReasonName(esp_reset_reason_t reason) {
    switch (reason) {
      case ESP_RST_POWERON:   return "power_on";
      case ESP_RST_SW:        return "software";
      case ESP_RST_PANIC:     return "panic";
      case ESP_RST_INT_WDT:   return "interrupt_wdt";
      case ESP_RST_TASK_WDT:  return "task_wdt";
      case ESP_RST_WDT:       return "other_wdt";
      case ESP_RST_DEEPSLEEP: return "deep_sleep";
      case ESP_RST_BROWNOUT:  return "brownout";
      default:                return "unknown";
    }
  }
};
