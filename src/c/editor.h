#pragma once
#include <stdbool.h>

typedef struct {
  char pattern[7];
  char message[201];
} Editor;

typedef enum { EDIT_OK, IMPOSSIBLE, INCOMPLETE, FULL } EditResult;

bool editor_mark(Editor *editor, char mark);
EditResult editor_commit(Editor *editor);
void editor_undo(Editor *editor);
