#include "listener.h"
#include "morse_codec.h"
#include <string.h>

// Goertzel bins from 400 to 1000 Hz, spaced at the frame resolution (50 Hz).
// Require a narrow peak, so ordinary broadband noise cannot key the decoder.
static bool tone(const int16_t *samples) {
  static const int16_t coeff[] = {8091, 8064, 8035, 8002, 7966, 7927, 7884, 7839, 7791, 7740, 7686, 7629, 7568};
  int32_t energy = 0;
  for (int i = 0; i < 320; i++) {
    int32_t x = samples[i] / 16;
    energy += x*x;
  }
  if (energy < 320*9) return false;
  for (unsigned k = 0; k < sizeof(coeff)/sizeof(*coeff); k++) {
    int32_t a = 0, b = 0;
    for (int i = 0; i < 320; i++) {
      int32_t next = samples[i]/16 + (int32_t)(((int64_t)coeff[k]*a)>>12) - b;
      b = a;
      a = next;
    }
    int64_t power = (int64_t)a*a + (int64_t)b*b - (((int64_t)coeff[k]*a*b)>>12);
    if (power > (int64_t)energy*52) return true;
  }
  return false;
}

static void append(Listener *l, char ch) {
  size_t n = strlen(l->text.message);
  if (n == sizeof(l->text.message)-1) {
    memmove(l->text.message, l->text.message+1, --n);
  }
  l->text.message[n] = ch;
  l->text.message[n+1] = 0;
}

bool listen_frame(Listener *l, const int16_t *samples) {
  if (tone(samples)) {
    if (l->tone_ms < 2000) l->tone_ms += 20;
    l->gap_ms = 0;
    return false;
  }
  if (l->gap_ms < 2000) l->gap_ms += 20;
  if (l->tone_ms) {
    int duration = l->tone_ms;
    l->tone_ms = 0;
    if (duration < l->unit_ms/2 || duration > 5*l->unit_ms) return false;
    l->separated = false;
    if (!editor_mark(&l->text, duration >= 2*l->unit_ms ? '-' : '.')) l->invalid = true;
    return true;
  }
  if (l->gap_ms >= 2*l->unit_ms && l->text.pattern[0]) {
    char c = morse_decode_pattern(l->text.pattern);
    append(l, l->invalid || !c ? '?' : c);
    l->text.pattern[0] = 0;
    l->invalid = false;
    return true;
  }
  if (l->gap_ms >= 5*l->unit_ms && !l->separated && l->text.message[0]) {
    append(l, ' ');
    l->separated = true;
    return true;
  }
  return false;
}
