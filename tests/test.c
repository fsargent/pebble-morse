#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "listener.h"
#include "morse_codec.h"

static void frames(Listener *l, int hz, int count) {
  static unsigned seed = 1;
  for (int f=0; f<count; f++) {
    int16_t block[320];
    for (int i=0; i<320; i++) {
      seed = 1664525*seed + 1013904223;
      block[i] = (int)(seed>>22) - 512 + 3000*sin(6.283185307179586*hz*(320*f+i)/16000);
    }
    listen_frame(l, block);
  }
}

int main(void) {
  Editor e = {0};
  for (const char *c=MORSE_GUIDE; *c; c++) {
    char code[7];
    assert(morse_encode_char(*c, code, sizeof(code)));
    for (char *p=code; *p; p++) assert(editor_mark(&e,*p));
    assert(editor_commit(&e)==EDIT_OK);
  }
  assert(!strcmp(e.message, MORSE_GUIDE));
  editor_undo(&e);
  assert(strlen(e.message)==strlen(MORSE_GUIDE)-1);
  strcpy(e.pattern,".-.-");
  assert(editor_commit(&e)==INCOMPLETE);
  assert(!editor_mark(&e,'-'));
  assert(!strcmp(e.pattern,".-.-"));
  editor_undo(&e);
  assert(!strcmp(e.pattern,".-."));
  memset(e.message,'A',200);
  assert(editor_commit(&e)==FULL && !strcmp(e.pattern,".-."));
  for (int n=3; n<=10; n++) {
    for (int hz=400; hz<=1000; hz+=25) {
      Listener l = {.unit_ms=20*n};
      frames(&l,0,50);
      frames(&l,1800,n);
      frames(&l,0,7*n);
      assert(!*l.text.message);
      for (const char *p="... --- ... / .-"; *p; p++) {
        if (*p==' ') { frames(&l,0,2*n); continue; }
        if (*p=='/') { frames(&l,0,2*n); continue; }
        frames(&l,hz,*p=='.'?n:3*n);
        frames(&l,0,n);
      }
      frames(&l,0,2*n);
      assert(!strcmp(l.text.message,"SOS A"));
    }
  }
  puts("Editor and 200 noisy Morse decoding cases passed");
}
