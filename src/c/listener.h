#pragma once
#include <stdint.h>
#include "editor.h"

typedef struct {
  Editor text;
  int unit_ms, tone_ms, gap_ms;
  bool invalid, separated;
} Listener;

// Feed one 20 ms frame at 16 kHz. Returns true when the display changes.
bool listen_frame(Listener *l, const int16_t *samples);
