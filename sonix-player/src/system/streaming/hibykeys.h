#ifndef HIBYKEYS_H
#define HIBYKEYS_H

#include <stdbool.h>
#include <stddef.h>

// The Qobuz application keys, read from the stock HiBy player on this device.
//
// Where Sonix runs beside the stock firmware (Hidizs AP80 Pro Max, from the
// card), the stock player is still installed as /usr/bin/hiby_player, and the
// pair of keys Qobuz asks every application for is inside it as plain text,
// beside the text of its own login request. This looks them up there, at
// startup, when no streaming-keys file provides them. Nothing is copied
// anywhere: the values are read from the owner's own firmware each time the
// player starts, stay in memory, and are never written to the card or the log.
// They are not in this source either -- only the way to find them is.
//
// Tidal: the client secret can be had the very same way (hibytidal.h); only
// the client id is assembled at run time, and that one is a public value.
//
// SONIX_HIBY_BIN names another file to read, for the simulator.

// Installed in place of HiBy OS (SONIX_INTERNAL) the stock player is gone from
// /usr/bin. The owner can give Sonix their own copy of it, taken from their own
// firmware file: hiby_player in the root of the card is copied to
// HIBY_PLAYER_COPY, in the player's memory, at start-up (streamkeys.c), and
// the keys are read from there the same way. It never goes into a firmware
// image or a release.
#define HIBY_PLAYER_COPY "/usr/data/sonix/hiby_player"
#define HIBY_PLAYER_CARD_NAME "hiby_player"
#ifdef SONIX_INTERNAL
#define HIBYKEYS_BIN HIBY_PLAYER_COPY
#else
#define HIBYKEYS_BIN "/usr/bin/hiby_player"
#endif

// False when the file is not there or the keys are not where they are expected
// (another firmware version may lay them out differently). `id` and `secret`
// are left empty then.
bool hibykeys_qobuz(char *id, size_t id_size, char *secret, size_t secret_size);

#endif /* HIBYKEYS_H */
