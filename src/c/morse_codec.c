#include "morse_codec.h"
#include <string.h>

static const struct {
  char ch;
  const char *pat;
} k_map[] = {
  {'A', ".-"}, {'B', "-..."}, {'C', "-.-."}, {'D', "-.."}, {'E', "."},
  {'F', "..-."}, {'G', "--."}, {'H', "...."}, {'I', ".."}, {'J', ".---"},
  {'K', "-.-"}, {'L', ".-.."}, {'M', "--"}, {'N', "-."}, {'O', "---"},
  {'P', ".--."}, {'Q', "--.-"}, {'R', ".-."}, {'S', "..."}, {'T', "-"},
  {'U', "..-"}, {'V', "...-"}, {'W', ".--"}, {'X', "-..-"}, {'Y', "-.--"},
  {'Z', "--.."},
  {'0', "-----"}, {'1', ".----"}, {'2', "..---"}, {'3', "...--"}, {'4', "....-"},
  {'5', "....."}, {'6', "-...."}, {'7', "--..."}, {'8', "---.."}, {'9', "----."},
  {'.', ".-.-.-"}, {',', "--..--"}, {'?', "..--.."},
};

bool morse_is_supported_char(char c) {
  if (c >= 'a' && c <= 'z') {
    c = (char)(c - 'a' + 'A');
  }
  for (unsigned i = 0; i < sizeof(k_map) / sizeof(k_map[0]); i++) {
    if (k_map[i].ch == c) {
      return true;
    }
  }
  return false;
}

bool morse_encode_char(char c, char *out, size_t out_sz) {
  if (!out || out_sz < 2) {
    return false;
  }
  if (c >= 'a' && c <= 'z') {
    c = (char)(c - 'a' + 'A');
  }
  for (unsigned i = 0; i < sizeof(k_map) / sizeof(k_map[0]); i++) {
    if (k_map[i].ch == c) {
      strncpy(out, k_map[i].pat, out_sz - 1);
      out[out_sz - 1] = '\0';
      return true;
    }
  }
  return false;
}

char morse_decode_pattern(const char *pattern) {
  if (!pattern || !pattern[0]) {
    return 0;
  }
  for (unsigned i = 0; i < sizeof(k_map) / sizeof(k_map[0]); i++) {
    if (strcmp(pattern, k_map[i].pat) == 0) {
      return k_map[i].ch;
    }
  }
  return 0;
}

bool morse_has_prefix(const char *pattern) {
  size_t len = strlen(pattern);
  for (unsigned i = 0; i < sizeof(k_map) / sizeof(k_map[0]); i++) {
    if (strncmp(pattern, k_map[i].pat, len) == 0) {
      return true;
    }
  }
  return false;
}
