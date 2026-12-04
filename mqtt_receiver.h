#pragma once

#include <PubSubClient.h>
#include <WiFi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "ha_discovery.h"
#include "message_scroller.h"
#include "settings.h"

// Non-blocking-by-design MQTT subscriber: runs in the network task and
// hands messages to the display through a FreeRTOS queue.
class MqttReceiver {
 public:
  MqttReceiver() : client(wifiClient) {
    client.setSocketTimeout(SOCKET_TIMEOUT_S);
    client.setBufferSize(BUFFER_BYTES);
    client.setCallback([this](char*, uint8_t* payload, unsigned int length) {
      enqueue(payload, length);
    });
  }

  void attach(QueueHandle_t messageQueue) { queue = messageQueue; }

  // Publishes the retained health state; false means nothing was sent (disabled, no topic, or offline).
  bool publishStatus(const String& payload) {
    if (settings.statusTopic.isEmpty() || !client.connected()) return false;
    return client.publish(settings.statusTopic.c_str(), payload.c_str(), true);
  }

  // Wi-Fi dropped: discard the dead socket so we reconnect cleanly when it returns.
  void networkLost() {
    client.disconnect();
    announcePending = false;
    retryDelayMs = RETRY_MIN_MS;
    nextAttemptAt = 0;
  }

  uint32_t connectionCount() const { return connections; }

  void configure(const MqttSettings& newSettings) {
    announceOffline();
    client.disconnect();
    announcePending = false;
    settings = newSettings;
    client.setServer(settings.host.c_str(), settings.port);
    retryDelayMs = RETRY_MIN_MS;
    nextAttemptAt = 0;
  }

  void service(uint32_t now) {
    if (!settings.enabled || settings.host.isEmpty() || settings.topic.isEmpty()) return;
    if (client.connected()) {
      client.loop();
      announceIfPending(now);
      return;
    }
    if ((int32_t)(now - nextAttemptAt) < 0) return;

    if (connect()) {
      retryDelayMs = RETRY_MIN_MS;
    } else {
      nextAttemptAt = now + retryDelayMs;
      retryDelayMs = (retryDelayMs * 2 < RETRY_MAX_MS) ? retryDelayMs * 2 : RETRY_MAX_MS;
    }
  }

 private:
  static const uint8_t  SOCKET_TIMEOUT_S = 2;
  static const uint8_t  WILL_QOS = 0;
  static const uint16_t BUFFER_BYTES = 1024;  // discovery payloads are ~500 bytes
  static const uint32_t RETRY_MIN_MS = 2000;
  static const uint32_t RETRY_MAX_MS = 60000;

  String deviceId() const { return "wopr_" + String((uint32_t)ESP.getEfuseMac(), HEX); }

  // A clean disconnect does not trigger the last-will, so say "offline" explicitly.
  void announceOffline() {
    if (!client.connected() || settings.statusTopic.isEmpty()) return;
    String availability = HaDiscovery::availabilityTopic(settings.statusTopic);
    client.publish(availability.c_str(), HaDiscovery::offlinePayload(), true);
  }

  bool connect() {
    String clientId = deviceId();
    const char* user = settings.user.isEmpty() ? nullptr : settings.user.c_str();
    const char* pass = settings.user.isEmpty() ? nullptr : settings.password.c_str();

    bool reportStatus = !settings.statusTopic.isEmpty();
    String availability = HaDiscovery::availabilityTopic(settings.statusTopic);
    const char* willTopic = reportStatus ? availability.c_str() : nullptr;

    if (!client.connect(clientId.c_str(), user, pass, willTopic, WILL_QOS, true,
                        HaDiscovery::offlinePayload())) {
      return false;
    }
    if (!client.subscribe(settings.topic.c_str())) {
      client.disconnect();
      return false;
    }
    connections++;
    announcePending = reportStatus;
    nextAnnounceAt = 0;
    return true;
  }

  // Discovery is retained, so a failed attempt is simply retried until it succeeds.
  void announceIfPending(uint32_t now) {
    if (!announcePending || (int32_t)(now - nextAnnounceAt) < 0) return;
    if (HaDiscovery::publishAll(client, deviceId(), settings.statusTopic)) {
      announcePending = false;
    } else {
      nextAnnounceAt = now + RETRY_MIN_MS;
    }
  }

  // Keeps printable ASCII only (the font's range); a full queue drops the message.
  void enqueue(const uint8_t* payload, unsigned int length) {
    Message message;
    uint8_t n = 0;
    for (unsigned int i = 0; i < length && n < MESSAGE_MAX_CHARS; i++) {
      char c = (char)payload[i];
      if (c >= ' ' && c <= '~') message.text[n++] = c;
    }
    message.text[n] = '\0';
    if (n > 0 && queue != nullptr) xQueueSend(queue, &message, 0);
  }

  WiFiClient wifiClient;
  PubSubClient client;
  MqttSettings settings;
  QueueHandle_t queue = nullptr;
  uint32_t retryDelayMs = RETRY_MIN_MS;
  uint32_t nextAttemptAt = 0;
  uint32_t nextAnnounceAt = 0;
  uint32_t connections = 0;
  bool announcePending = false;
};
