#include "safe_file.h"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

bool tg_safe_open(TgSafeFile* s, const char* path) {
  s->f = NULL;
  if(path == NULL || !path[0]) return false;
  int n = snprintf(s->path, sizeof(s->path), "%s", path);
  if(n < 0 || n + 6 > (int) sizeof(s->part)) return false;
  snprintf(s->part, sizeof(s->part), "%.*s.part", n, path);
  s->f = fopen(s->part, "wb");
  return s->f != NULL;
}

static bool replace(const char* part, const char* path) {
#ifdef _WIN32
  wchar_t from[2500], to[2500];
  if(!MultiByteToWideChar(CP_ACP, 0, part, -1, from, 2500) || !MultiByteToWideChar(CP_ACP, 0, path, -1, to, 2500)) return false;
  return MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
  return rename(part, path) == 0;
#endif
}

bool tg_safe_close(TgSafeFile* s, bool toDisk) {
  if(s->f == NULL) return false;
  bool ok = fflush(s->f) == 0 && !ferror(s->f);
  if(ok && toDisk) {
#ifdef _WIN32
    ok = _commit(_fileno(s->f)) == 0;
#else
    ok = fsync(fileno(s->f)) == 0;
#endif
  }
  ok = fclose(s->f) == 0 && ok;
  s->f = NULL;
  if(ok) ok = replace(s->part, s->path);
  if(!ok) remove(s->part);
  return ok;
}

bool tg_safe_write(const char* path, const void* data, size_t size, bool toDisk) {
  TgSafeFile s;
  if(!tg_safe_open(&s, path)) return false;
  fwrite(data, 1, size, s.f);  // a short write shows in ferror
  return tg_safe_close(&s, toDisk);
}
