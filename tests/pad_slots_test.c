// Which controller plays as which player (pad_slots.h).

#include <stdio.h>

#include "pad_slots.h"

static int fails;
#define CHECK(c) do { if(!(c)) { printf("line %d: %s\n", __LINE__, #c); fails++; } } while(0)
#define SLOTS(a, b) CHECK(p.slot[0] == (a) && p.slot[1] == (b))

int main(void) {
  // One controller: player 1, before and after it is used.
  PadSlots p = {0};
  CHECK(pad_added(&p, 5));
  CHECK(!pad_added(&p, 5));
  SLOTS(5, 0);
  CHECK(!pad_input(&p, 5));
  SLOTS(5, 0);
  // Gone and back (a new id).
  pad_removed(&p, 5);
  SLOTS(0, 0);
  pad_added(&p, 6);
  SLOTS(6, 0);

  // Two, used in order: they stay.
  p = (PadSlots) {0};
  pad_added(&p, 1); pad_added(&p, 2);
  pad_input(&p, 1); pad_input(&p, 2); pad_input(&p, 1);
  SLOTS(1, 2);
  // Player 1's comes back while player 2 plays on.
  pad_removed(&p, 1);
  SLOTS(0, 2);
  pad_added(&p, 3);
  SLOTS(3, 2);
  pad_input(&p, 3);
  SLOTS(3, 2);

  // The first is a ghost: the real one becomes player 1.
  p = (PadSlots) {0};
  pad_added(&p, 1); pad_added(&p, 2);
  CHECK(pad_input(&p, 2));
  SLOTS(2, 1);
  CHECK(!pad_input(&p, 2));

  // Two ghosts, and the real one third; then a second real one.
  p = (PadSlots) {0};
  pad_added(&p, 1); pad_added(&p, 2); pad_added(&p, 3); pad_added(&p, 4);
  SLOTS(1, 2);
  CHECK(pad_input(&p, 3));
  SLOTS(3, 1);
  CHECK(pad_input(&p, 4));
  SLOTS(3, 4);
  // A ghost that wakes up later takes nobody's place.
  CHECK(!pad_input(&p, 1));
  SLOTS(3, 4);

  // The real one goes and comes back: its place again.
  p = (PadSlots) {0};
  pad_added(&p, 1); pad_added(&p, 2);
  pad_input(&p, 2);
  pad_removed(&p, 2);
  SLOTS(0, 1);
  pad_added(&p, 7);
  pad_input(&p, 7);
  SLOTS(7, 1);

  // No more than there is room for.
  p = (PadSlots) {0};
  for(uint32_t i = 1; i <= PAD_MAX; i++) CHECK(pad_added(&p, i));
  CHECK(!pad_added(&p, 99));
  CHECK(!pad_input(&p, 99));

  if(!fails) printf("ok\n");
  return fails != 0;
}
