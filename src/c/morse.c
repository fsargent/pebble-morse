#include <pebble.h>

#include "ui.h"

int main(void) {
  translator_window_push();

  APP_LOG(APP_LOG_LEVEL_DEBUG, "morse main");

  app_event_loop();
  return 0;
}
