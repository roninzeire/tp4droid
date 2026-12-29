// Files written whole or not at all: beside the old one, then put in its place, so an app
// closed (or a disk filled) halfway leaves what was there before.
#ifndef TG_SAFE_FILE_H
#define TG_SAFE_FILE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef struct {
  FILE* f;  // write here; NULL when it couldn't be opened
  char path[2500], part[2500];
} TgSafeFile;

// Opens path's ".part" for writing (binary).
bool tg_safe_open(TgSafeFile* s, const char* path);

// Closes it and puts it in path's place, if all of it was written. toDisk also waits for the
// disk itself, so it outlasts a battery that dies right after (some milliseconds: not in a race).
bool tg_safe_close(TgSafeFile* s, bool toDisk);

bool tg_safe_write(const char* path, const void* data, size_t size, bool toDisk);

#endif
