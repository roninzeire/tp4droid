// Looks for broken pictures over a whole race, on a computer or on a device (no window, no SDL):
//
//   sweep <rom> <input script> <first frame> <last frame> <out folder> <name> [native from] [every]
//
// Every picture a 120 Hz screen shows (each frame and the one in between) is compared, in blocks of
// 16x16, with the one before and the one after: a block that differs from both far more than they
// differ from each other flashed. Prints the totals and the worst pictures, writes those (with
// their neighbours) and one picture in <every> frames as PPM files. Run it with an option on and off:
// what only the first shows is the option's.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "input_script.h"
#include "port/port.h"

#define MAXW 512
#define KEEP 6
typedef struct { uint32_t px[MAXW * 224]; int w; long frame; int half; } Pic;
typedef struct { double score; Pic pic[3]; } Spike;

static uint8_t fb[TG_FB_WIDTH * TG_FB_HEIGHT * 4];
static Pic seq[3];
static Spike worst[KEEP];
static int have;
static double total, blackMost;
static long pictures, blackFrame, flashes;

static void grab(TgGame* game, Pic* p, long frame, int half) {
  tg_game_get_pixels(game, fb);
  const uint32_t* wide = tg_game_wide_pixels(game);
  p->frame = frame, p->half = half;
  p->w = wide ? 256 + 2 * tg_game_wide_margin(game) : 256;
  if(wide) memcpy(p->px, wide, (size_t) p->w * 224 * 4);
  else for(int y = 0; y < 224; y++) for(int x = 0; x < 256; x++)
    memcpy(&p->px[y * 256 + x], fb + ((size_t) (16 + y * 2) * TG_FB_WIDTH + x * 2) * 4, 4);
}

static bool far(uint32_t a, uint32_t b) {
  for(int s = 0; s < 24; s += 8) if(abs((int) (a >> s & 255) - (int) (b >> s & 255)) > 48) return true;
  return false;
}

static void save(const Pic* p, const char* dir, const char* name, const char* tag) {
  char path[1024];
  snprintf(path, sizeof(path), "%s/%s-%s-%06ld%s.ppm", dir, name, tag, p->frame, p->half ? "h" : "");
  FILE* f = fopen(path, "wb");
  if(f == NULL) return;
  fprintf(f, "P6\n%d 224\n255\n", p->w);
  for(int i = 0; i < p->w * 224; i++) {
    uint8_t rgb[3] = {(uint8_t) (p->px[i] >> 16), (uint8_t) (p->px[i] >> 8), (uint8_t) p->px[i]};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

static void push(TgGame* game, long frame, int half) {
  memmove(&seq[0], &seq[1], 2 * sizeof(Pic));
  grab(game, &seq[2], frame, half);
  if(++have < 3 || seq[0].w != seq[1].w || seq[1].w != seq[2].w) return;
  int w = seq[1].w, black = 0;
  double score = 0;
  for(int by = 0; by < 14; by++) for(int bx = 0; bx + 16 <= w; bx += 16) {
    int ab = 0, bc = 0, ac = 0;
    for(int y = by * 16; y < by * 16 + 16; y++) for(int x = bx; x < bx + 16; x++) {
      uint32_t a = seq[0].px[y * w + x], b = seq[1].px[y * w + x], c = seq[2].px[y * w + x];
      if(a != b) ab += far(a, b);
      if(b != c) bc += far(b, c);
      if(a != c) ac += far(a, c);
      black += (b & 0xFFFFFF) == 0;
    }
    double s = ((ab < bc ? ab : bc) - ac) / 256.0 - 0.25;
    if(s > 0) score += s;
  }
  pictures++, total += score;
  if(score > 2) flashes++;
  if(black > blackMost) blackMost = black, blackFrame = seq[1].frame;
  int least = 0;
  for(int i = 0; i < KEEP; i++) {
    if(worst[i].score > 0 && labs(worst[i].pic[1].frame - seq[1].frame) < 3) {  // one per place
      if(score <= worst[i].score) return;
      least = i;
      break;
    }
    if(worst[i].score < worst[least].score) least = i;
  }
  if(score > worst[least].score) {
    worst[least].score = score;
    memcpy(worst[least].pic, seq, sizeof(seq));
  }
}

int main(int argc, char** argv) {
  if(argc < 7) { fprintf(stderr, "sweep <rom> <script> <first> <last> <folder> <name> [native from] [every]\n"); return 2; }
  long first = atol(argv[3]), last = atol(argv[4]), nativeFrom = argc > 7 ? atol(argv[7]) : 0, every = argc > 8 ? atol(argv[8]) : 0;
  TgRom rom;
  TgRomStatus status = tg_rom_load_any(argv[1], &rom);
  if(status != TG_ROM_OK) { fprintf(stderr, "%s\n", tg_rom_status_message(status)); return 1; }
  static TgInputScript script;
  char error[256];
  if(!tg_input_script_load(argv[2], &script, error, sizeof(error))) { fprintf(stderr, "%s\n", error); return 1; }
  TgGame* game = tg_game_create(&rom);
  if(game == NULL) return 1;
  tg_game_set_interp(game, true);
  tg_game_set_port_mode(game, nativeFrom > 0 ? TG_PORT_OFF : TG_PORT_NATIVE);
  static Pic now;
  for(long frame = 0; frame < last; frame++) {
    tg_input_script_advance(&script, (uint32_t) frame);
    if(script.resetPending) { tg_game_reset(game, true); script.resetPending = false; }
    for(int i = 0; i < script.pokeCount; i++) ((uint8_t*) tg_game_wram(game))[script.pokeAdr[i]] = script.pokeVal[i];
    script.pokeCount = 0;
    if(script.unlockPending) {
      uint8_t open[3] = {script.unlock & 15, (script.unlock >> 4) & 15, (script.unlock >> 8) & 15};
      tg_game_unlock(game, open);
      script.unlockPending = false;
    }
    if(nativeFrom > 0 && frame == nativeFrom) tg_game_set_port_mode(game, TG_PORT_NATIVE);
    tg_port_race_frames = script.smooth ? 1 : 3;
    if(script.fullview != tg_port_full_view) tg_game_set_full_view(game, script.fullview);
    tg_game_set_tall_road(game, script.tallRoad);
    tg_game_set_rival_view(game, script.rivalView);
    tg_game_set_infinite_fuel(game, script.infiniteFuel);
    if(script.wide != tg_port_wide_margin) tg_game_set_wide(game, script.wide);
    if(script.sideBySide != tg_port_side_by_side) tg_game_set_side_by_side(game, script.sideBySide);
    tg_game_set_input(game, 1, script.state[1]);
    tg_game_set_input(game, 2, script.state[2]);
    tg_game_run_frame(game);
    if(frame + 1 < first) continue;
    if(every > 0 && (frame + 1) % every == 0) { grab(game, &now, frame + 1, 0); save(&now, argv[5], argv[6], "look"); }
    if(tg_game_interp(game, 0.5f)) push(game, frame + 1, 1);
    tg_game_interp(game, 1.0f);  // the frame itself
    push(game, frame + 1, 0);
  }
  printf("%s: %ld pictures, total %.0f, flashes %ld, black most %.1f%% at %ld; worst", argv[6], pictures, total, flashes,
         100 * blackMost / (224.0 * seq[1].w), blackFrame);
  for(int i = 0; i < KEEP; i++) {
    if(worst[i].score <= 0) continue;
    printf(" %ld%s=%.1f", worst[i].pic[1].frame, worst[i].pic[1].half ? "h" : "", worst[i].score);
    if(worst[i].score > 1.5) for(int k = 0; k < 3; k++) save(&worst[i].pic[k], argv[5], argv[6], "worst");
  }
  printf("\n");
  return 0;
}
