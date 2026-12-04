#pragma once

#include <ArduinoOTA.h>
#include <WiFi.h>
#include "brightness_control.h"
#include "config_page.h"
#include "health_report.h"
#include "mqtt_receiver.h"
#include "settings.h"
#include "wifi_config.h"

// Runs Wi-Fi, OTA, the settings page and MQTT in their own task so slow
// network operations never stall the display loop.
class NetworkService {
 public:
  NetworkService()
      : page(store,
             [this](const MqttSettings& s) {
               mqtt.configure(s);
               nextHealthAt = 0;
             },
             [this](uint8_t value) { if (brightness != nullptr) brightness->set(value); }) {}

  void start(QueueHandle_t messageQueue, BrightnessControl& brightnessControl) {
    mqtt.attach(messageQueue);
    brightness = &brightnessControl;
    xTaskCreate(&NetworkService::taskEntry, "network", STACK_BYTES, this, TASK_PRIORITY, nullptr);
  }

 private:
  static const uint32_t STACK_BYTES = 8192;
  static const UBaseType_t TASK_PRIORITY = 1;
  static const uint32_t POLL_INTERVAL_MS = 5;
  static const uint32_t WIFI_RETRY_MS = 30000;
  static const uint32_t HEALTH_INTERVAL_MS = 5UL * 60UL * 1000UL;

  static void taskEntry(void* self) { static_cast<NetworkService*>(self)->run(); }

  // Never rounds to zero ticks, which would turn the poll loop into a busy yield.
  static TickType_t pollTicks() {
    TickType_t ticks = pdMS_TO_TICKS(POLL_INTERVAL_MS);
    return ticks > 0 ? ticks : 1;
  }

  void run() {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    nextWifiRetryAt = millis() + WIFI_RETRY_MS;
    mqtt.configure(store.load());
    brightness->set(store.loadBrightness());

    for (;;) {
      service(millis());
      vTaskDelay(pollTicks());
    }
  }

  void service(uint32_t now) {
    if (WiFi.status() != WL_CONNECTED) {
      handleWifiDown(now);
      return;
    }
    if (!wifiWasUp) handleWifiUp();

    ArduinoOTA.handle();
    page.service();
    mqtt.service(now);
    if (mqtt.connectionCount() != seenMqttConnections) {
      seenMqttConnections = mqtt.connectionCount();
      nextHealthAt = 0;
    }
    publishHealthIfDue(now);
  }

  // The driver auto-reconnects; this is a backstop if it gets stuck (e.g. AP rebooted).
  void handleWifiDown(uint32_t now) {
    if (wifiWasUp) {
      wifiWasUp = false;
      mqtt.networkLost();
      nextWifiRetryAt = now + WIFI_RETRY_MS;
      return;
    }
    if ((int32_t)(now - nextWifiRetryAt) >= 0) {
      WiFi.disconnect(false);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      nextWifiRetryAt = now + WIFI_RETRY_MS;
    }
  }

  // Restarts OTA after a reconnect so its sockets and mDNS record follow the new link.
  void handleWifiUp() {
    if (servicesStarted) ArduinoOTA.end();
    ArduinoOTA.setHostname(OTA_HOSTNAME);
    ArduinoOTA.setPassword(OTA_PASSWORD);
    ArduinoOTA.begin();
    if (!servicesStarted) {
      page.begin();
      servicesStarted = true;
    }
    wifiWasUp = true;
  }

  // Retries every pass until the broker accepts it, then waits a full interval.
  void publishHealthIfDue(uint32_t now) {
    if ((int32_t)(now - nextHealthAt) < 0) return;
    if (mqtt.publishStatus(HealthReport::toJson())) nextHealthAt = now + HEALTH_INTERVAL_MS;
  }

  SettingsStore store;
  MqttReceiver mqtt;
  ConfigPage page;
  bool servicesStarted = false;
  bool wifiWasUp = false;
  uint32_t nextWifiRetryAt = 0;
  uint32_t seenMqttConnections = 0;
  uint32_t nextHealthAt = 0;
  BrightnessControl* brightness = nullptr;
};
