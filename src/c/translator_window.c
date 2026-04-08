#include "ui.h"
#include "morse_codec.h"
#include <pebble.h>
#include <stdio.h>
#include <string.h>

#define PAT_MAX 14
#define MSG_MAX 200

static Window *s_window;
static TextLayer *s_msg_layer;
static TextLayer *s_pat_layer;
static TextLayer *s_hint_layer;

static char s_pat[PAT_MAX + 1];
static char s_msg[MSG_MAX + 1];
static AppTimer *s_ui_timer;

static void refresh(void) {
  static char patline[PAT_MAX + 8];
  snprintf(patline, sizeof(patline), "[%s]", s_pat);
  text_layer_set_text(s_pat_layer, patline);
  text_layer_set_text(s_msg_layer, s_msg[0] ? s_msg : "(empty)");
}

static void refresh_timer_cb(void *data) {
  (void)data;
  s_ui_timer = NULL;
  refresh();
}

/** Coalesce redraws so raw press handlers return quickly; helps the OS accept the next press. */
static void schedule_refresh(void) {
  if (s_ui_timer) {
    app_timer_cancel(s_ui_timer);
    s_ui_timer = NULL;
  }
  s_ui_timer = app_timer_register(1, refresh_timer_cb, NULL);
}

static void raw_button_up(ClickRecognizerRef ref, void *ctx) {
  (void)ref;
  (void)ctx;
}

static void commit_letter(void) {
  if (!s_pat[0]) {
    return;
  }
  char ch = morse_decode_pattern(s_pat);
  s_pat[0] = '\0';
  if (!ch) {
    refresh();
    return;
  }
  size_t len = strlen(s_msg);
  if (len < MSG_MAX - 1) {
    s_msg[len] = ch;
    s_msg[len + 1] = '\0';
  }
  refresh();
}

static void append_dot(ClickRecognizerRef ref, void *ctx) {
  (void)ref;
  (void)ctx;
  size_t n = strlen(s_pat);
  if (n >= PAT_MAX - 1) {
    return;
  }
  s_pat[n] = '.';
  s_pat[n + 1] = '\0';
  schedule_refresh();
}

static void append_dash(ClickRecognizerRef ref, void *ctx) {
  (void)ref;
  (void)ctx;
  size_t n = strlen(s_pat);
  if (n >= PAT_MAX - 1) {
    return;
  }
  s_pat[n] = '-';
  s_pat[n + 1] = '\0';
  schedule_refresh();
}

static void select_short(ClickRecognizerRef ref, void *ctx) {
  (void)ref;
  (void)ctx;
  if (s_pat[0]) {
    commit_letter();
    return;
  }
  size_t len = strlen(s_msg);
  if (len < MSG_MAX - 1) {
    s_msg[len] = ' ';
    s_msg[len + 1] = '\0';
  }
  refresh();
}

static void back_click(ClickRecognizerRef ref, void *ctx) {
  (void)ref;
  (void)ctx;
  window_stack_pop(true);
}

static void click_cfg(void *ctx) {
  (void)ctx;
  /* Raw down on press. Non-NULL up completes the recognizer cycle (NULL up can drop fast repeats). */
  window_raw_click_subscribe(BUTTON_ID_UP, append_dot, raw_button_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, append_dash, raw_button_up, NULL);
  window_single_click_subscribe(BUTTON_ID_SELECT, select_short);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}

static void window_load(Window *window) {
  (void)window;
  Layer *root = window_get_root_layer(s_window);
  GRect b = layer_get_bounds(root);
  int16_t xm = PBL_IF_ROUND_ELSE(10, 4);

  s_msg_layer = text_layer_create(GRect(xm, PBL_IF_ROUND_ELSE(28, 8), b.size.w - 2 * xm, 72));
  text_layer_set_text_color(s_msg_layer, GColorWhite);
  text_layer_set_background_color(s_msg_layer, GColorClear);
  text_layer_set_font(s_msg_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18));
  text_layer_set_text_alignment(s_msg_layer, GTextAlignmentCenter);
  text_layer_set_text(s_msg_layer, "(empty)");
  layer_add_child(root, text_layer_get_layer(s_msg_layer));

  s_pat_layer = text_layer_create(GRect(xm, PBL_IF_ROUND_ELSE(104, 84), b.size.w - 2 * xm, 40));
  text_layer_set_text_color(s_pat_layer, GColorWhite);
  text_layer_set_background_color(s_pat_layer, GColorClear);
  text_layer_set_font(s_pat_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
  text_layer_set_text_alignment(s_pat_layer, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_pat_layer));

  s_hint_layer = text_layer_create(GRect(xm, PBL_IF_ROUND_ELSE(150, 128), b.size.w - 2 * xm, 60));
  text_layer_set_text_color(s_hint_layer, GColorWhite);
  text_layer_set_background_color(s_hint_layer, GColorClear);
  text_layer_set_font(s_hint_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(s_hint_layer, GTextAlignmentCenter);
  text_layer_set_text(s_hint_layer, "UP=. DOWN=-\nSEL=letter or space");
  layer_add_child(root, text_layer_get_layer(s_hint_layer));

  s_pat[0] = '\0';
  s_msg[0] = '\0';
  refresh();
}

static void window_unload(Window *window) {
  (void)window;
  if (s_ui_timer) {
    app_timer_cancel(s_ui_timer);
    s_ui_timer = NULL;
  }
  text_layer_destroy(s_msg_layer);
  text_layer_destroy(s_pat_layer);
  text_layer_destroy(s_hint_layer);
  s_msg_layer = NULL;
}

void translator_window_push(void) {
  if (!s_window) {
    s_window = window_create();
    window_set_background_color(s_window, GColorBlack);
    window_set_click_config_provider_with_context(s_window, click_cfg, NULL);
    window_set_window_handlers(s_window, (WindowHandlers){
        .load = window_load,
        .unload = window_unload,
    });
  }
  window_stack_push(s_window, true);
}
