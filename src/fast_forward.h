// Fast forward (from Top Gear PC 2.4.0, by Chris Bradshaw): while its button is held the game
// runs this many times as fast; 0 is off. The speeds offered, and the next one on or back.
// (The Android launcher has the same list: Prefs.FAST_SPEEDS.)
#ifndef TG_FAST_FORWARD_H
#define TG_FAST_FORWARD_H

static const int kFastSpeeds[] = {0, 2, 3, 4, 6, 8};

static inline int tg_fast_index(int speed) {
  for(int i = 0; i < 6; i++) if(kFastSpeeds[i] == speed) return i;
  return -1;
}

static inline int tg_step_fast(int speed, int s) {
  int i = tg_fast_index(speed);
  return kFastSpeeds[((i < 0 ? 0 : i) + s + 6) % 6];
}

#endif
