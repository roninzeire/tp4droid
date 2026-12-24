// Which controller plays as which player.
//
// Every controller connected is kept open. The first two take the two places as they come, and
// a place whose controller hasn't been touched yet goes to the first one that is: a handheld
// may show the system more controllers than it has, and the real one may come last.
#ifndef TG_PAD_SLOTS_H
#define TG_PAD_SLOTS_H

#include <stdbool.h>
#include <stdint.h>

enum { PAD_MAX = 8 };

typedef struct PadSlots {
  int n;
  uint32_t id[PAD_MAX];  // the controllers open, in the order they came (0: none)
  bool used[PAD_MAX];    // a button or a stick of it was moved
  uint32_t slot[2];      // player 1's and 2's (0: none)
} PadSlots;

static inline int pad_find(const PadSlots* p, uint32_t id) {
  for(int i = 0; i < p->n; i++) if(p->id[i] == id) return i;
  return -1;
}

static inline bool pad_free(const PadSlots* p, int s) {
  int i = p->slot[s] ? pad_find(p, p->slot[s]) : -1;
  return i < 0 || !p->used[i];
}

static inline void pad_fill(PadSlots* p) {
  for(int s = 0; s < 2; s++) {
    for(int i = 0; i < p->n && !p->slot[s]; i++) if(p->slot[1 - s] != p->id[i]) p->slot[s] = p->id[i];
  }
}

static inline bool pad_added(PadSlots* p, uint32_t id) {
  if(!id || p->n == PAD_MAX || pad_find(p, id) >= 0) return false;
  p->id[p->n] = id;
  p->used[p->n++] = false;
  pad_fill(p);
  return true;
}

static inline void pad_removed(PadSlots* p, uint32_t id) {
  int i = pad_find(p, id);
  if(i < 0) return;
  for(p->n--; i < p->n; i++) {
    p->id[i] = p->id[i + 1];
    p->used[i] = p->used[i + 1];
  }
  for(int s = 0; s < 2; s++) if(p->slot[s] == id) p->slot[s] = 0;
  pad_fill(p);
}

// A button or a stick of it was moved. True if the players' controllers changed.
static inline bool pad_input(PadSlots* p, uint32_t id) {
  int i = pad_find(p, id);
  if(i < 0 || p->used[i]) return false;
  int s = pad_free(p, 0) ? 0 : pad_free(p, 1) ? 1 : -1;
  p->used[i] = true;
  if(s < 0 || p->slot[s] == id) return false;
  uint32_t old = p->slot[s];
  if(p->slot[1 - s] == id) p->slot[1 - s] = old;
  else if(s == 0 && pad_free(p, 1) && old) p->slot[1] = old;
  p->slot[s] = id;
  return true;
}

#endif
