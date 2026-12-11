#ifndef HIBYSETUP_H
#define HIBYSETUP_H

#include "lvgl/lvgl.h"

// "Set up Qobuz & Tidal", for Sonix installed in place of HiBy OS
// (SONIX_INTERNAL): Qobuz and Tidal read their application keys from HiBy's
// own player program (hibykeys.h), which that install removes. This puts a copy
// of it back in the player's memory, taken from Hidizs's own firmware: fetched
// from Hidizs's download (hibyfw.h), or from the firmware file put on the card.
// Then Sonix restarts, and the keys are there. Outside the internal build both
// calls do nothing.

// The explanation and the button, for the "no keys" state of the Qobuz and
// Tidal pages. UI thread.
void hibysetup_add_row(lv_obj_t *container);

// Looks in the root of the card for the firmware (hibyfw.h's card names) and
// takes the program out of it, then offers a restart. Only when no copy is
// there yet, or a hiby-firmware.upt has been put on the card since the last
// try. Blocking, a few seconds: call from a worker thread.
void hibysetup_card_check(const char *card_root);

#endif /* HIBYSETUP_H */
