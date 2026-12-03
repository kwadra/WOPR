**Example can be found here:** https://www.instagram.com/p/DNQoYr7NbLt/

**WOPR.ino**

This is the original code I uploaded


**WOPR-Dual**

Credit to WesleySwipes on Makerworld for this version - This makes the two display areas independant, the right side showing 2 vertical dots traveling up/down randomly in the middle with the rest of the lights being random.
Example here: https://makerworld.com/en/models/1739254-wopr-10-inch-rack-mount?replyId=4222306&replyType=1

**Wi-Fi and OTA setup**

Copy `wifi_config.example.h` to `wifi_config.h`, then set your Wi-Fi SSID,
Wi-Fi password, and a strong OTA password in `wifi_config.h`. That file is
excluded from Git so credentials are not checked in. The ESP32 connects to the
configured Wi-Fi network and enables Arduino OTA when connected; the display
continues running if Wi-Fi is unavailable.
