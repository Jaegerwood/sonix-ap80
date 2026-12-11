#ifndef HIBYFW_H
#define HIBYFW_H

#include <stdbool.h>
#include <stddef.h>

// Takes HiBy's own player program (usr/bin/hiby_player) out of a stock
// firmware file for the Hidizs AP80 Pro Max, so Sonix installed in place of
// HiBy OS can read the Qobuz and Tidal keys from it (hibykeys.h) without the
// owner having to unpack anything.
//
// The firmware is the file Hidizs publishes for its owners, ap80max.upt: an ISO
// 9660 image (with Joliet names) whose ota_v0 folder holds the root file system
// as a squashfs (LZO), cut into numbered 512 KiB pieces. Only the parts of it
// that lead to the one file are read: over HTTP that is a few megabytes of the
// 44 MB, fetched with Range requests, so no card space is needed for it.
//
// Nothing is kept but the program itself, in the player's own memory; it never
// goes into a firmware image or a release of this project.

// Hidizs's own download of the AP80 Pro Max firmware V1.2 (2026-03-30), linked
// from its Download Center (hidizs.net/pages/download-center).
#define HIBYFW_URL "https://drive.usercontent.google.com/download?id=1s-FSmQG0kPh1dLYLiIU8LAT_3rXID4Br&export=download&confirm=t"

// Card file names looked for, in this order: the firmware from Hidizs, renamed
// so it cannot be mistaken for a Sonix update, or under its own name.
#define HIBYFW_CARD_NAME "hiby-firmware.upt"
#define HIBYFW_CARD_NAME_STOCK "ap80max.upt"

// Progress, 0..total bytes of the program written, from the worker thread.
typedef void (*hibyfw_progress_fn)(long done, long total, void *user);

// Extracts from a firmware file (`upt_path`) or from a URL serving one (Range
// requests) into `dest`, through dest.tmp and a rename. The result is checked
// to be a 32-bit little-endian MIPS executable. False with a short English
// reason in `err` on failure; nothing is left behind then. `cancel`, if not
// NULL, is polled between reads. Blocking: call from a worker thread.
bool hibyfw_extract_file(const char *upt_path, const char *dest, char *err, size_t err_size,
						 hibyfw_progress_fn progress, void *user);
#ifndef HIBYFW_STANDALONE
bool hibyfw_extract_url(const char *url, const char *dest, char *err, size_t err_size, volatile bool *cancel,
						hibyfw_progress_fn progress, void *user);
#endif

#endif /* HIBYFW_H */
