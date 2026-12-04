#pragma once

#include <atomic>
#include <stdint.h>

// Hands a brightness change from the network task to the display loop,
// which is the only code allowed to talk to the LED driver over SPI.
class BrightnessControl {
 public:
  void set(uint8_t value) {
    requested.store(value);
    pending.store(true);
  }

  bool take(uint8_t& value) {
    if (!pending.exchange(false)) return false;
    value = requested.load();
    return true;
  }

 private:
  std::atomic<uint8_t> requested{0};
  std::atomic<bool> pending{false};
};
