#ifndef EXTRAS_H
#define EXTRAS_H

// The extras of the internal build (make target INTERNAL=1): the icon packs and
// the extra fonts, which do not fit in the AP80 Pro Max's 45 MiB rootfs
// partition next to the rest of Sonix. They live on the userdata partition, in
// SONIX_EXTRAS_DIR (/usr/data/sonix/extras), and come from the card:
//
//   <card>/sonix-extras/VERSION        any text; a change means "install again"
//   <card>/sonix-extras/icons/...      the icon packs
//   <card>/sonix-extras/fonts/custom/  the extra fonts
//
// After the card is mounted, a background thread compares the card's VERSION
// with the installed one and, when they differ, copies the folder over. Any card
// will do, once: the copy stays in the player's own memory until a factory
// reset, so the card can be swapped for any other afterwards.
//
// Does nothing in the SD build (the extras are on the card already) and on the
// host.
void extras_start(void);

#endif /* EXTRAS_H */
