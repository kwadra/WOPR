#pragma once

#include <stdint.h>

static constexpr char WIFI_SSID[] = "your-wifi-ssid";
static constexpr char WIFI_PASSWORD[] = "your-wifi-password";
static constexpr char OTA_HOSTNAME[] = "wopr-dual";
static constexpr char OTA_PASSWORD[] = "replace-with-a-strong-password";

// Login for the settings web page (HTTP basic auth).
static constexpr char WEB_ADMIN_USER[] = "admin";
static constexpr char WEB_ADMIN_PASSWORD[] = "replace-with-a-strong-password";

// First-boot MQTT defaults; once saved from the web page, stored values win.
// Leave MQTT_DEFAULT_HOST empty to keep MQTT disabled until configured.
static constexpr char MQTT_DEFAULT_HOST[] = "";
static constexpr uint16_t MQTT_DEFAULT_PORT = 1883;
static constexpr char MQTT_DEFAULT_USER[] = "";
static constexpr char MQTT_DEFAULT_PASSWORD[] = "";
static constexpr char MQTT_DEFAULT_TOPIC[] = "wopr/message";
