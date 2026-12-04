**Example can be found here:** https://www.instagram.com/p/DNQoYr7NbLt/

**WOPR.ino**

This is the original code I uploaded


**WOPR-Dual**

Credit to WesleySwipes on Makerworld for this version - This makes the two display areas independant, the right side showing 2 vertical dots traveling up/down randomly in the middle with the rest of the lights being random.
Example here: https://makerworld.com/en/models/1739254-wopr-10-inch-rack-mount?replyId=4222306&replyType=1

**Wi-Fi and OTA setup**

Copy `wifi_config.example.h` to `wifi_config.h`, then set your Wi-Fi SSID,
Wi-Fi password, OTA password, and web page login in `wifi_config.h`. That file
is excluded from Git so credentials are not checked in. The ESP32 connects to
the configured Wi-Fi network and enables Arduino OTA when connected; the
display continues running if Wi-Fi is unavailable.

**MQTT scrolling messages**

Install the **PubSubClient** library (Nick O'Leary) alongside MD_MAX72XX.
Short messages (printable ASCII, up to 64 characters, up to 8 queued) published
to the configured topic scroll right-to-left across the first 24 columns while
the rest of the display keeps showing random dots. When no message is active
the whole display shows random dots as before.

Once the board is on Wi-Fi, browse to `http://<device-ip>/` (log in with
`WEB_ADMIN_USER` / `WEB_ADMIN_PASSWORD`) to set the display brightness (0-15)
and the broker host, port, username, password, and topic. Changes apply
immediately and are saved in flash.
`MQTT_DEFAULT_*` in `wifi_config.h` only seed the first boot. The page uses
plain HTTP with basic auth, so use it only on a trusted network.

**Health reporting and Home Assistant**

Every 5 minutes (and right after connecting to the broker) the device publishes
a retained JSON snapshot to the status topic (default `wopr/status`; blank
disables it and Home Assistant discovery): `uptime_s`, `reset_reason`,
`free_heap`, `min_free_heap`, `temp_c`, `task_stack_free` (network task) and
`rssi`.

**Network resilience.** The display never waits on the network (it runs in its
own task). If Wi-Fi drops, the animation continues and the device retries every
30 s as a backstop to the driver's auto-reconnect; on return it restarts OTA and
reconnects MQTT immediately (retries back off 2 s to 60 s while the broker is
unreachable), then republishes discovery and a fresh health snapshot. Messages
published while the device is offline are not delivered later (QoS 0).

It also announces itself through Home Assistant MQTT Discovery: on every
connect it publishes retained sensor configs under `homeassistant/sensor/...`,
so a "WOPR" device with one diagnostic sensor per field appears automatically
(MQTT integration must be set up with discovery enabled, the default prefix is
`homeassistant`). Availability is published to `<status topic>/availability`
(`online`/`offline`, with a last-will so a lost connection shows as offline).
