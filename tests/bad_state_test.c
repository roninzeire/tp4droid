// A damaged saved machine (Top Gear 3000's championships are whole machines) is turned down,
// and the game goes on as it was.
//
//   bad_state_test <Top Gear | Top Gear 2 | Top Gear 3000 ROM>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "rom.h"

static int bad;
#define CHECK(c, ...) do { if(!(c)) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); bad = 1; } } while(0)

static uint8_t* copy(const uint8_t* d, int n) {
  uint8_t* c = malloc((size_t) n + 1);
  memcpy(c, d, (size_t) n);
  return c;
}

static void put32(uint8_t* p, uint32_t v) { for(int i = 0; i < 4; i++) p[i] = (uint8_t) (v >> 8 * i); }

static uint8_t* save(TgGame* g, int* size) {
  *size = tg_game_save_state(g, NULL);
  uint8_t* d = malloc((size_t) *size);
  tg_game_save_state(g, d);
  return d;
}

int main(int argc, char** argv) {
  TgRom rom;
  if(argc < 2 || tg_rom_load_any(argv[1], &rom) != TG_ROM_OK) { printf("skipped: no ROM\n"); return 77; }
  TgGame* g = tg_game_create(&rom);
  for(int i = 0; i < 400; i++) tg_game_run_frame(g);
  int size;
  uint8_t* good = save(g, &size);
  for(int i = 0; i < 60; i++) tg_game_run_frame(g);
  int nowSize;
  uint8_t* now = save(g, &nowSize);

  // Cut short, with and without a length that owns up to it.
  int turned = 0, tried = 0;
  for(int n = 0; n < size; n += n < 64 ? 1 : 1 + size / 97) {
    for(int k = 0; k < 2; k++) {
      uint8_t* d = copy(good, n);
      if(k == 1 && n >= 12) put32(d + 8, (uint32_t) n);
      tried++;
      if(!tg_game_load_state(g, d, n)) turned++;
      free(d);
    }
  }
  CHECK(turned == tried, "cut short: %d of %d turned down", turned, tried);
  // Longer than it should be.
  uint8_t* longer = calloc(1, (size_t) size + 100);
  memcpy(longer, good, (size_t) size);
  put32(longer + 8, (uint32_t) size + 100);
  CHECK(!tg_game_load_state(g, longer, size + 100), "too long");
  free(longer);
  CHECK(!tg_game_load_state(g, good, -1), "a negative size");
  // After all of that the game is where it was.
  int s2;
  uint8_t* after = save(g, &s2);
  CHECK(s2 == nowSize && memcmp(after, now, (size_t) s2) == 0, "the machine changed");
  free(after);

  // Bytes changed anywhere: turned down or not, nothing breaks.
  srand(1);
  int refused = 0, rounds = argc > 2 ? atoi(argv[2]) : 60;
  for(int r = 0; r < rounds; r++) {
    uint8_t* d = copy(good, size);
    for(int k = 0; k < 40; k++) {
      int at = 12 + (int) (((unsigned) rand() * 32768u + (unsigned) rand()) % (unsigned) (size - 12));
      // Half of them right after the memories, where the chips' own registers are.
      if(k & 1) at = r % 2 ? 12 + rand() % 160 : size - 1 - rand() % 3000;
      d[at] = (uint8_t) rand();
    }
    if(!tg_game_load_state(g, d, size)) refused++;
    free(d);
  }
  printf("changed at random: %d of %d turned down\n", refused, rounds);
  // The good one still loads, and gives what it held.
  CHECK(tg_game_load_state(g, good, size), "the good state");
  after = save(g, &s2);
  CHECK(s2 == size && memcmp(after, good, (size_t) size) == 0, "the good state came back different");
  free(after);
  for(int i = 0; i < 30; i++) tg_game_run_frame(g);
  free(good);
  free(now);
  tg_game_destroy(g);
  tg_rom_free(&rom);
  if(!bad) printf("bad_state: ok\n");
  return bad;
}
