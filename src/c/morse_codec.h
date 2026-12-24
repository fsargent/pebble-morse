#pragma once

#include <stdbool.h>
#include <stddef.h>

/** ITU-style Morse pattern using '.' and '-', null-terminated. Max pattern 8 + 1. */
bool morse_encode_char(char c, char *out, size_t out_sz);

/** Decode one letter; returns 0 if unknown. */
char morse_decode_pattern(const char *pattern);

/** True if c is supported for encode (A-Z, 0-9, minimal punctuation). */
bool morse_is_supported_char(char c);

bool morse_has_prefix(const char *pattern);

#define MORSE_GUIDE "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,?"
