#pragma once

#include <MD_MAX72xx.h>

static const uint8_t MESSAGE_MAX_CHARS   = 64;
static const uint8_t MESSAGE_QUEUE_DEPTH = 8;

struct Message {
  char text[MESSAGE_MAX_CHARS + 1];
};

// Scrolls one message right-to-left across the first `viewportCols` columns.
class MessageScroller {
 public:
  MessageScroller(MD_MAX72XX& display, uint8_t viewportCols, uint16_t stepMs)
      : display(display), viewportCols(viewportCols), stepMs(stepMs) {}

  bool active() const { return running; }

  void start(const char* text, uint32_t now) {
    columnCount = 0;
    for (const char* p = text; *p != '\0'; ++p) {
      uint8_t glyph[GLYPH_MAX_COLS];
      uint8_t width = display.getChar((uint8_t)*p, sizeof(glyph), glyph);
      for (uint8_t i = 0; i < width && columnCount < MAX_COLUMNS; i++) {
        columns[columnCount++] = glyph[i];
      }
      if (columnCount < MAX_COLUMNS) columns[columnCount++] = 0;  // gap between characters
    }
    scrollPos = 0;
    nextStepAt = now;
    running = columnCount > 0;
  }

  void step(uint32_t now) {
    if (!running || (int32_t)(now - nextStepAt) < 0) return;

    draw();
    scrollPos++;
    nextStepAt = now + stepMs;
    if (scrollPos > columnCount + viewportCols) running = false;
  }

 private:
  static const uint8_t  GLYPH_MAX_COLS = 8;
  static const uint8_t  ROWS = 8;
  static const uint16_t MAX_COLUMNS = MESSAGE_MAX_CHARS * (GLYPH_MAX_COLS + 1);

  // Viewport column i shows message column (scrollPos + i - viewportCols).
  void draw() {
    for (uint8_t i = 0; i < viewportCols; i++) {
      int16_t idx = (int16_t)scrollPos + i - viewportCols;
      uint8_t bits = (idx >= 0 && idx < (int16_t)columnCount) ? columns[idx] : 0;
      for (uint8_t y = 0; y < ROWS; y++) display.setPoint(y, i, (bits >> y) & 1u);
    }
  }

  MD_MAX72XX& display;
  const uint8_t viewportCols;
  const uint16_t stepMs;
  uint8_t  columns[MAX_COLUMNS];
  uint16_t columnCount = 0;
  uint16_t scrollPos = 0;
  uint32_t nextStepAt = 0;
  bool running = false;
};
