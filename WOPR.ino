/*
  WOPR-style calc-flicker for 5x MAX7219 8x8 matrices (1x5 chain)
  Board: Wemos D1 Mini (ESP8266)
  Effect: random pixel flicker for ACTIVE_MS, then hold (no changes) for PAUSE_MS.
*/

#include <MD_MAX72xx.h>       // use <MD_MAX72xx.h> if your install needs it
#include <SPI.h>

// -------- CONFIG --------
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW   // change to PAROLA_HW if layout differs
#define MAX_DEVICES   5                     // number of 8x8 modules
const uint8_t CS_PIN = D8;                  // Wemos D1 Mini CS pin (ESP8266)

// Canvas size
const uint8_t H = 8;
const uint8_t W = MAX_DEVICES * 8;

// Brightness 0–15 (fixed)
const uint8_t INTENSITY = 1;

// Flicker timing (ms) — make these whatever you want
uint16_t ACTIVE_MS = 1000;   // time spent flickering
uint16_t PAUSE_MS  = 1000;   // time holding the frame

// Flicker feel
const uint16_t FPS = 45;           // how fast we try to update during ACTIVE_MS
const uint16_t TOGGLES_PER_FRAME = 20; // how many random pixels we change per frame

// -------- GLOBALS --------
MD_MAX72XX mx(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

enum Phase { ACTIVE, PAUSE };
Phase phase = ACTIVE;

uint32_t nextFrame = 0;
uint16_t frameDelay = 1000 / FPS;

uint32_t phaseEnd = 0;

// Simple fast RNG
uint32_t rng32() {
  static uint32_t x = 0xA3C59AC3u;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  return x;
}
uint16_t urand16(uint16_t n) { return (uint16_t)(rng32() % n); }

inline void setPx(uint8_t x, uint8_t y, bool on) {
  if (x < W && y < H) mx.setPoint(y, x, on);  // MD_MAX72XX takes (row=y, col=x)
}

void doFlickerFrame() {
  // Change a handful of random pixels; each gets a random on/off state
  for (uint16_t i = 0; i < TOGGLES_PER_FRAME; i++) {
    uint8_t x = urand16(W);
    uint8_t y = urand16(H);
    bool on = (urand16(2) == 0);
    setPx(x, y, on);
  }
}

void setup() {
  mx.begin();
  mx.control(MD_MAX72XX::SHUTDOWN, false);
  mx.control(MD_MAX72XX::INTENSITY, INTENSITY);
  mx.clear();

  // Start in ACTIVE phase
  phase = ACTIVE;
  phaseEnd = millis() + ACTIVE_MS;
  nextFrame = millis() + frameDelay;

  // Nudge RNG
  rng32(); rng32(); rng32();
}

void loop() {
  uint32_t now = millis();

  // Handle phase transitions
  if ((int32_t)(now - phaseEnd) >= 0) {
    if (phase == ACTIVE) {
      phase = PAUSE;
      phaseEnd = now + PAUSE_MS;   // freeze display as-is
    } else {
      phase = ACTIVE;
      phaseEnd = now + ACTIVE_MS;
    }
  }

  // During ACTIVE, update at FPS; during PAUSE do nothing (frozen frame)
  if (phase == ACTIVE && (int32_t)(now - nextFrame) >= 0) {
    nextFrame = now + frameDelay;
    doFlickerFrame();
  }
}
