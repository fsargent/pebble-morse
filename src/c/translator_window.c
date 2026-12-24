#include "ui.h"
#include "editor.h"
#include "morse_codec.h"
#include <pebble.h>

static Window *s_window;
static Editor draft, practice;

static EditResult s_status;
#define ACCENT PBL_IF_COLOR_ELSE(GColorMediumSpringGreen, GColorWhite)

static void label(GContext *ctx, const char *text, const char *font, int x, int y,
                  int width, GColor color) {
  graphics_context_set_text_color(ctx, color);
  graphics_draw_text(ctx, text, fonts_get_system_font(font), GRect(x - width/2, y, width, 50),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

#include "listener.h"

typedef enum { HOME, TYPE, TRAIN, GUIDE, LISTEN } Mode;
static Mode mode;
static const char *items[] = {"Type", "Trainer", "Guide",
#ifdef PBL_MICROPHONE
  "Listen",
#endif
};
#define COUNT ((int)(sizeof(items)/sizeof(items[0])))
#define GUIDE_LEN ((int)sizeof(MORSE_GUIDE)-1)
static int menu, guide, target, score, review = -1;
static bool retry, helped;
static Listener receiver = {.unit_ms = 100};
static const char *mic_status = "Select to start";
static bool recording;

static void symbols(GContext *ctx, const char *pattern, int x, int row, int unit, GColor color) {
  int total = 0;
  for (int i=0; pattern[i]; i++) total += pattern[i] == '.' ? 2 : 4;
  int left = x - (total-1)*unit/2;
  graphics_context_set_fill_color(ctx, color);
  for (int i=0; pattern[i]; i++) {
    if (pattern[i] == '.') {
      graphics_fill_circle(ctx, GPoint(left+unit/2,row), unit/2);
      left += 2*unit;
    } else {
      graphics_fill_rect(ctx, GRect(left,row-unit/2,3*unit,unit), unit/2, GCornersAll);
      left += 4*unit;
    }
  }
}

static void guide_row(GContext *ctx, int index, int x, int y, bool selected) {
  char code[7], letter[] = {MORSE_GUIDE[(index+GUIDE_LEN)%GUIDE_LEN], 0};
  morse_encode_char(letter[0], code, sizeof(code));
  int unit = x >= 100 ? 7 : 4;
  GColor color = selected ? ACCENT : GColorWhite;
  if (selected) {
    graphics_context_set_stroke_color(ctx, color);
    graphics_draw_round_rect(ctx, GRect(4,y-x/7,2*x-8,2*(x/7)+2), 6);
  }
  label(ctx, letter, x >= 100 ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD,
        x*2/5, y-(x >= 100 ? 16 : 12), 28, color);
  symbols(ctx, code, x+x/5, y, unit, color);
}

static void trainer(GContext *ctx, int x, int y, bool large) {
  char code[7], letter[] = {MORSE_GUIDE[target], 0}, status[32];
  morse_encode_char(*letter, code, sizeof(code));
  snprintf(status, sizeof(status), "Streak %d", score);
  label(ctx, s_status == IMPOSSIBLE ? "Invalid mark" : retry ? "Try again" : status, FONT_KEY_GOTHIC_18_BOLD, x, y/5-6, 2*x, ACCENT);
  label(ctx, letter, FONT_KEY_BITHAM_42_BOLD, x, y/2-24, 56, GColorWhite);
  if (score < 3 || helped) {
    symbols(ctx, code, x, y-7, large ? 9 : 6, ACCENT);
  } else {
    label(ctx, "From memory", FONT_KEY_GOTHIC_14_BOLD, x, y-17, 2*x, ACCENT);
  }
  graphics_context_set_stroke_color(ctx, GColorWhite);
  graphics_draw_line(ctx, GPoint(x/2,y+6), GPoint(x+x/2,y+6));
  if (practice.pattern[0]) {
    symbols(ctx, practice.pattern, x, y+y/4+3, large ? 9 : 6, GColorWhite);
  } else {
    label(ctx, "Up dot / Down dash", FONT_KEY_GOTHIC_14_BOLD, x, y+y/4-6, 2*x, GColorWhite);
  }
  label(ctx, !practice.pattern[0] && score >= 3 && !helped ? "Select for hint" : "Select to check", FONT_KEY_GOTHIC_14_BOLD, x, y*3/2+1, 2*x, GColorWhite);
}

static void check_answer(void) {
  if (!practice.pattern[0]) {
    if (score >= 3) {
      helped = true;
      review = target;
    }
    return;
  }
  if (morse_decode_pattern(practice.pattern) != MORSE_GUIDE[target]) {
    retry = helped = true;
    score = 0;
    review = target;
    vibes_short_pulse();
  } else {
    retry = false;
    if (!helped) score++;
    helped = false;
    if (review >= 0 && target != review) {
      target = review;
      review = -1;
    } else {
      target = (target+1)%GUIDE_LEN;
    }
  }
  practice.pattern[0] = 0;
}

#ifdef PBL_MICROPHONE
static void audio_data(const int16_t *samples, size_t count, void *context) {
  if (count == 320 && listen_frame(&receiver, samples))
    layer_mark_dirty(window_get_root_layer(s_window));
}

static void stopped(MicCaptureStopReason reason, void *context) {
  recording = false;
  mic_status = "Mic stopped";
  layer_mark_dirty(window_get_root_layer(s_window));
}

static void toggle_mic(void) {
  if (recording) {
    mic_capture_stop();
    recording = false;
    mic_status = "Select to start";
    return;
  }
  MicCaptureStartResult result = mic_capture_start((MicCaptureHandlers){
      .data = audio_data, .stopped = stopped}, NULL);
  recording = result == MicCaptureStartOk;
  if (recording) {
    receiver = (Listener){.unit_ms = receiver.unit_ms};
    mic_status = "Select to stop";
  } else {
    mic_status = result == MicCaptureStartErrPermissionDenied ? "Allow mic on phone" :
                 result == MicCaptureStartErrBusy ? "Mic busy" : "Mic unavailable";
  }
}
#endif

static void choice(GContext *ctx, char mark, int x, int y, bool large) {
  Editor next = draft;
  bool valid = editor_mark(&next, mark);
  char value[] = {valid ? morse_decode_pattern(next.pattern) : ' ', 0};
  if (!value[0]) value[0] = '+';
  label(ctx, mark == '.' ? "UP" : "DOWN", FONT_KEY_GOTHIC_14_BOLD, x, y - 21, 44, GColorWhite);
  label(ctx, value, large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_18_BOLD,
        x, y - 5, 42, valid ? ACCENT : PBL_IF_COLOR_ELSE(GColorRed, GColorWhite));
}

static void draw(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  int x = bounds.size.w / 2, y = bounds.size.h / 2;
  bool large = bounds.size.w >= 200;
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  if (mode == HOME) {
    int step = y*2/6;
    label(ctx, "MORSE", FONT_KEY_GOTHIC_18_BOLD, x, y/4-12, 2*x, ACCENT);
    for (int i=0; i<COUNT; i++) {
      int row = y + (i-1)*step - step/3;
      if (i == menu) {
        graphics_context_set_fill_color(ctx, ACCENT);
        graphics_fill_rect(ctx, GRect(x/3,row-step/2,4*x/3,step), 8, GCornersAll);
      }
      label(ctx, items[i], large ? FONT_KEY_GOTHIC_28_BOLD : FONT_KEY_GOTHIC_18_BOLD,
            x, row-(large ? 18 : 12), x, i == menu ? GColorBlack : GColorWhite);
    }
    return;
  }
  if (mode == GUIDE) {
    for (int i=-2; i<=2; i++) guide_row(ctx, guide+i, x, y+i*y/3, !i);
    label(ctx, "SEL train", FONT_KEY_GOTHIC_14, x, y*5/3+2, 2*x, ACCENT);
    return;
  }
  if (mode == TRAIN) {
    trainer(ctx, x, y, large);
    return;
  }
  if (mode == LISTEN) {
    char speed[32];
    snprintf(speed, sizeof(speed), "%d WPM", (1200+receiver.unit_ms/2)/receiver.unit_ms);
    label(ctx, speed, FONT_KEY_GOTHIC_18_BOLD, x, y/3-10, 2*x, ACCENT);
    label(ctx, mic_status, FONT_KEY_GOTHIC_18_BOLD, x, y*3/2-14, 2*x, GColorWhite);
    symbols(ctx, receiver.text.pattern, x, y+y/5, large ? 9 : 6, ACCENT);
  }
  int side = x * 2 / 3;
  int n = strlen(draft.pattern);
  char preview[] = {morse_decode_pattern(draft.pattern), 0};

  // Keep the newest text visible, including a cursor after a trailing space.
  const char *font = large ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD;
  int width = PBL_IF_ROUND_ELSE(x * 3 / 2, 2*x - 8);
  char tail[32];
  const char *message = mode == LISTEN ? receiver.text.message : draft.message;
  size_t len = strlen(message);
  const char *start = message + (len > sizeof(tail)-3 ? len - (sizeof(tail)-3) : 0);
  snprintf(tail, sizeof(tail), "%s|", start);
  const char *visible = tail;
  while (*visible && graphics_text_layout_get_content_size(visible, fonts_get_system_font(font),
         GRect(0,0,1000,50), GTextOverflowModeWordWrap, GTextAlignmentCenter).w > width) {
    visible++;
  }
  if (mode == LISTEN) {
    label(ctx, len ? visible : recording ? "Listening" : "Up/down speed",
          font, x, y-25, width, GColorWhite);
    return;
  }
  label(ctx, len ? visible : "MORSE", font, x, y/3 - 8, width, GColorWhite);
  choice(ctx, '.', x-side, y, large);
  choice(ctx, '-', x+side, y, large);
  if (preview[0]) {
    label(ctx, preview, FONT_KEY_BITHAM_42_BOLD, x, y-27, 52, GColorWhite);
  } else {
    label(ctx, n ? "..." : "Ready", large ? FONT_KEY_GOTHIC_24_BOLD : FONT_KEY_GOTHIC_18_BOLD,
          x, y-(large ? 17 : 12), side+10, GColorWhite);
  }

  symbols(ctx, draft.pattern, x, y+y/3, large ? 9 : 6, ACCENT);
  const char *hint = s_status == IMPOSSIBLE ? "Invalid mark" : s_status == FULL ? "Text full" :
                     !n ? (len ? "Select for space" : "Up dot / Down dash") : preview[0] ? "Select to add" : "Keep typing";
  label(ctx, hint, large ? FONT_KEY_GOTHIC_18_BOLD : FONT_KEY_GOTHIC_14_BOLD,
        x, y + y/2 - 4, 2*x, GColorWhite);
  label(ctx, "Hold SEL undo", FONT_KEY_GOTHIC_14, x, y + y/2 + (large ? 18 : 12), 2*x, GColorWhite);
}

static void refresh(EditResult result) {
  s_status = result;
  if (result != EDIT_OK) vibes_short_pulse();
  layer_mark_dirty(window_get_root_layer(s_window));
}

static void mark(ClickRecognizerRef ref, void *ctx) {
  int delta = click_recognizer_get_button_id(ref) == BUTTON_ID_UP ? -1 : 1;
  switch (mode) {
    case HOME: menu = (menu+delta+COUNT)%COUNT; break;
    case GUIDE: guide = (guide+delta+GUIDE_LEN)%GUIDE_LEN; break;
    case LISTEN:
      if (!recording) {
        int unit = receiver.unit_ms + delta*20;
        receiver.unit_ms = unit < 60 ? 60 : unit > 200 ? 200 : unit;
      }
      break;
    case TRAIN:
    case TYPE:
      refresh(editor_mark(mode == TRAIN ? &practice : &draft, delta < 0 ? '.' : '-') ? EDIT_OK : IMPOSSIBLE);
      return;
  }
  refresh(EDIT_OK);
}

static void release(ClickRecognizerRef ref, void *ctx) {}

static void commit(ClickRecognizerRef ref, void *ctx) {
  switch (mode) {
    case HOME: mode = (Mode)(menu+1); break;
    case TYPE: refresh(editor_commit(&draft)); return;
    case GUIDE:
      target = guide;
      review = -1;
      score = 0;
      retry = helped = false;
      practice.pattern[0] = 0;
      mode = TRAIN;
      break;
    case TRAIN: check_answer(); break;
    case LISTEN:
#ifdef PBL_MICROPHONE
      toggle_mic();
#endif
      break;
  }
  refresh(EDIT_OK);
}

static void undo(ClickRecognizerRef ref, void *ctx) {
  if (mode == TRAIN || mode == TYPE) editor_undo(mode == TRAIN ? &practice : &draft);
  refresh(EDIT_OK);
}

static void back(ClickRecognizerRef ref, void *ctx) {
  if (mode == HOME) {
    window_stack_pop(true);
    return;
  }
#ifdef PBL_MICROPHONE
  if (recording) toggle_mic();
#endif
  mode = mode == TRAIN && menu == GUIDE-1 ? GUIDE : HOME;
  refresh(EDIT_OK);
}

static void click_cfg(void *ctx) {
  window_raw_click_subscribe(BUTTON_ID_UP, mark, release, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, mark, release, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, back);
  window_single_click_subscribe(BUTTON_ID_SELECT, commit);
  window_long_click_subscribe(BUTTON_ID_SELECT, 500, undo, NULL);
}

void translator_window_push(void) {
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  layer_set_update_proc(window_get_root_layer(s_window), draw);
  window_set_click_config_provider(s_window, click_cfg);
  window_stack_push(s_window, true);
}
