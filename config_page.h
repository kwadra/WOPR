#pragma once

#include <WebServer.h>
#include <functional>
#include "settings.h"
#include "wifi_config.h"

// Settings page for MQTT, protected by HTTP basic auth.
class ConfigPage {
 public:
  using SavedHandler = std::function<void(const MqttSettings&)>;
  using BrightnessHandler = std::function<void(uint8_t)>;

  ConfigPage(SettingsStore& store, SavedHandler onSaved, BrightnessHandler onBrightness)
      : server(HTTP_PORT), store(store), onSaved(onSaved), onBrightness(onBrightness) {}

  void begin() {
    server.on("/", HTTP_GET, [this]() {
      if (authorized()) sendForm(store.load(), store.loadBrightness(), "", false);
    });
    server.on("/save", HTTP_POST, [this]() {
      if (authorized()) handleSave();
    });
    server.begin();
  }

  void service() { server.handleClient(); }

 private:
  static const uint16_t HTTP_PORT = 80;
  static const int      HTTP_OK = 200;
  static const int      HTTP_BAD_REQUEST = 400;

  bool authorized() {
    if (server.authenticate(WEB_ADMIN_USER, WEB_ADMIN_PASSWORD)) return true;
    server.requestAuthentication();
    return false;
  }

  void handleSave() {
    MqttSettings next = store.load();
    next.enabled = server.hasArg("enabled");
    next.host = server.arg("host");
    next.user = server.arg("user");
    next.topic = server.arg("topic");
    next.statusTopic = server.arg("statusTopic");
    next.host.trim();
    next.user.trim();
    next.topic.trim();
    next.statusTopic.trim();

    // A blank password keeps the stored one; it is never sent back to the browser.
    if (server.hasArg("clearPassword")) {
      next.password = "";
    } else if (server.arg("password").length() > 0) {
      next.password = server.arg("password");
    }

    long port = server.arg("port").toInt();
    String brightnessArg = server.arg("brightness");
    long brightness = brightnessArg.isEmpty() ? -1 : brightnessArg.toInt();
    uint8_t shownBrightness = (uint8_t)constrain(brightness, BRIGHTNESS_MIN, BRIGHTNESS_MAX);
    String error = validate(next, port, brightness);
    if (!error.isEmpty()) {
      sendForm(next, shownBrightness, error, true);
      return;
    }

    next.port = (uint16_t)port;
    store.save(next);
    store.saveBrightness(shownBrightness);
    onSaved(next);
    onBrightness(shownBrightness);
    sendForm(next, shownBrightness, "Saved. Changes are applied immediately.", false);
  }

  static String validate(const MqttSettings& s, long port, long brightness) {
    if (brightness < BRIGHTNESS_MIN || brightness > BRIGHTNESS_MAX) return "Brightness must be 0-15.";
    if (port < SETTINGS_MIN_PORT || port > SETTINGS_MAX_PORT) return "Port must be 1-65535.";
    if (s.host.length() > SETTINGS_MAX_HOST_CHARS) return "Host is too long.";
    if (s.user.length() > SETTINGS_MAX_CREDENTIAL_CHARS) return "Username is too long.";
    if (s.password.length() > SETTINGS_MAX_CREDENTIAL_CHARS) return "Password is too long.";
    if (s.topic.length() > SETTINGS_MAX_TOPIC_CHARS) return "Topic is too long.";
    if (s.statusTopic.length() > SETTINGS_MAX_TOPIC_CHARS) return "Status topic is too long.";
    if (s.enabled && s.host.isEmpty()) return "Host is required when MQTT is enabled.";
    if (s.enabled && s.topic.isEmpty()) return "Topic is required when MQTT is enabled.";
    return "";
  }

  static String escapeHtml(const String& in) {
    String out;
    out.reserve(in.length());
    for (size_t i = 0; i < in.length(); i++) {
      switch (in[i]) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        case '\'': out += "&#39;"; break;
        default: out += in[i];
      }
    }
    return out;
  }

  void sendForm(const MqttSettings& s, uint8_t brightness, const String& notice, bool isError) {
    String html =
        "<!doctype html><html><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        "<title>WOPR MQTT</title>"
        "<style>body{font-family:sans-serif;max-width:28em;margin:1em auto;padding:0 1em}"
        "label{display:block;margin-top:.8em}input[type=text],input[type=password],"
        "input[type=number]{width:100%;box-sizing:border-box}.err{color:#b00}.ok{color:#060}"
        "</style></head><body><h1>WOPR MQTT</h1>";
    if (!notice.isEmpty()) {
      html += String("<p class=\"") + (isError ? "err" : "ok") + "\">" + escapeHtml(notice) + "</p>";
    }
    html += "<form method=\"post\" action=\"/save\">";
    html += "<label>Brightness (0-15)<input type=\"number\" name=\"brightness\" min=\"" +
            String(BRIGHTNESS_MIN) + "\" max=\"" + String(BRIGHTNESS_MAX) + "\" value=\"" +
            String(brightness) + "\"></label>";
    html += String("<label><input type=\"checkbox\" name=\"enabled\"") + (s.enabled ? " checked" : "") +
            "> Enabled</label>";
    html += "<label>Broker host<input type=\"text\" name=\"host\" maxlength=\"" +
            String(SETTINGS_MAX_HOST_CHARS) + "\" value=\"" + escapeHtml(s.host) + "\"></label>";
    html += "<label>Port<input type=\"number\" name=\"port\" min=\"" + String(SETTINGS_MIN_PORT) +
            "\" max=\"" + String(SETTINGS_MAX_PORT) + "\" value=\"" + String(s.port) + "\"></label>";
    html += "<label>Username<input type=\"text\" name=\"user\" maxlength=\"" +
            String(SETTINGS_MAX_CREDENTIAL_CHARS) + "\" value=\"" + escapeHtml(s.user) + "\"></label>";
    html += "<label>Password (blank keeps current)<input type=\"password\" name=\"password\" maxlength=\"" +
            String(SETTINGS_MAX_CREDENTIAL_CHARS) + "\" autocomplete=\"new-password\"></label>";
    html += "<label><input type=\"checkbox\" name=\"clearPassword\"> Clear stored password</label>";
    html += "<label>Topic<input type=\"text\" name=\"topic\" maxlength=\"" +
            String(SETTINGS_MAX_TOPIC_CHARS) + "\" value=\"" + escapeHtml(s.topic) + "\"></label>";
    html += "<label>Health status topic (blank disables)<input type=\"text\" name=\"statusTopic\" maxlength=\"" +
            String(SETTINGS_MAX_TOPIC_CHARS) + "\" value=\"" + escapeHtml(s.statusTopic) + "\"></label>";
    html += "<p><button type=\"submit\">Save</button></p></form></body></html>";

    server.send(isError ? HTTP_BAD_REQUEST : HTTP_OK, "text/html", html);
  }

  WebServer server;
  SettingsStore& store;
  SavedHandler onSaved;
  BrightnessHandler onBrightness;
};
