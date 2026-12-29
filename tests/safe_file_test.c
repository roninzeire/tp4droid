// Files written whole or not at all (src/safe_file.c).
#include <stdio.h>
#include <string.h>

#include "safe_file.h"

static int bad;
#define CHECK(c) do { if(!(c)) { printf("line %d: %s\n", __LINE__, #c); bad = 1; } } while(0)

static bool holds(const char* path, const char* text) {
  char b[64] = "";
  FILE* f = fopen(path, "rb");
  if(f == NULL) return false;
  size_t n = fread(b, 1, sizeof(b) - 1, f);
  fclose(f);
  return n == strlen(text) && memcmp(b, text, n) == 0;
}

static bool there(const char* path) {
  FILE* f = fopen(path, "rb");
  if(f) fclose(f);
  return f != NULL;
}

int main(void) {
  const char* path = "safe_file_test.txt", *part = "safe_file_test.txt.part";
  remove(path);
  remove(part);
  CHECK(tg_safe_write(path, "one", 3, false) && holds(path, "one") && !there(part));
  CHECK(tg_safe_write(path, "second", 6, true) && holds(path, "second") && !there(part));
  // Stopped halfway: the old file is still whole, and the next save goes through.
  TgSafeFile s;
  CHECK(tg_safe_open(&s, path));
  fputs("hal", s.f);
  fflush(s.f);
  CHECK(holds(path, "second"));
  fclose(s.f);
  CHECK(tg_safe_write(path, "third", 5, false) && holds(path, "third") && !there(part));
#ifdef __linux__
  // A full disk: reported, and the old file kept.
  CHECK(tg_safe_open(&s, path));
  fclose(s.f);
  s.f = fopen("/dev/full", "wb");
  fputs("lost", s.f);
  CHECK(!tg_safe_close(&s, false) && holds(path, "third") && !there(part));
#endif
  // A write that failed (a file opened only for reading): the same.
  CHECK(tg_safe_open(&s, path));
  fclose(s.f);
  s.f = fopen(part, "rb");
  fputs("lost", s.f);
  CHECK(!tg_safe_close(&s, false) && holds(path, "third") && !there(part));
  CHECK(!tg_safe_write("no such folder/x", "a", 1, false));
  CHECK(!tg_safe_write("", "a", 1, false));
  remove(path);
  return bad;
}
