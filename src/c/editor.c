#include "editor.h"
#include "morse_codec.h"
#include <string.h>

bool editor_mark(Editor *editor, char mark) {
  char *pattern = editor->pattern;
  size_t n = strlen(pattern);
  if (n + 1 >= sizeof(editor->pattern)) return false;
  pattern[n] = mark;
  pattern[n + 1] = 0;
  if (morse_has_prefix(pattern)) return true;
  pattern[n] = 0;
  return false;
}

EditResult editor_commit(Editor *editor) {
  size_t n = strlen(editor->message);
  if (n + 1 >= sizeof(editor->message)) return FULL;
  char letter = editor->pattern[0] ? morse_decode_pattern(editor->pattern) : ' ';
  if (!letter) return INCOMPLETE;
  editor->message[n] = letter;
  editor->message[n + 1] = 0;
  editor->pattern[0] = 0;
  return EDIT_OK;
}

void editor_undo(Editor *editor) {
  char *target = editor->pattern[0] ? editor->pattern : editor->message;
  size_t n = strlen(target);
  if (n) target[n - 1] = 0;
}
