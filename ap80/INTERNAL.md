# Sonix installed in place of HiBy OS (AP80 Pro Max)

> [!CAUTION]
> **Experimental and untested on a real player.** This replaces the player's
> operating system. Keep a copy of the stock firmware (`ap80max.upt`) before
> you start, and read "Going back" below first.

The normal sonix-ap80 build runs from the SD card beside HiBy OS. This one is
flashed into the player like the HiBy R1 build of Sonix: no boot menu, no
`sonix` folder on the card, any card works.

## What goes where

| | where | size |
|---|---|---|
| Sonix, its fonts, languages, skins | the system partition (`mtd2`, 45 MiB) | about 40 MiB |
| icon packs and extra fonts ("extras") | internal storage, `/usr/data/sonix/extras` | about 16 MiB |
| settings, sessions | internal storage, `/usr/data` | small |

The extras do not fit in the system partition, so they are installed
separately, once, from any card.

## Install

1. Charge the player. Keep your stock firmware file.
2. Download `ap80max.upt` and `sonix-ap80-extras.zip` from this repository's
   Releases.
3. Copy `ap80max.upt` to the root of the card. In HiBy OS: *System Settings >
   Firmware Update > via SD Card*. (From the boot menu's HiBy entry if you use
   the Rockbox boot menu.) Wait for it to restart into Sonix.
4. Unzip `sonix-ap80-extras.zip` to the root of a card, so that there is a
   `sonix-extras` folder with a `VERSION` file in it, and start the player with
   that card. Sonix says *Installing Sonix extras from the card...* and then
   *Sonix extras installed*. The folder can be deleted from the card afterwards.
5. Delete `ap80max.upt` from the card.

A factory reset in Sonix wipes the internal storage, extras included: put the
`sonix-extras` folder on a card again afterwards. A newer `VERSION` on the card
replaces the installed extras.

## Updates

*Settings > System > Update firmware > Via internet* asks this repository's
releases (tags `v<version>`, e.g. `v2.0.8.2`) for a newer `ap80max.upt`.
*From SD card* flashes an `ap80max.upt` on the card.

New versions of the original fork arrive by themselves:
`.github/workflows/follow-upstream.yml` looks once a day for a new release of
Fos4ity/sonix-ap80 (`ap80-v2.0.9`), merges it into `internal-install`, builds
it and publishes `v2.0.9.1` straight away. When the merge clashes with the
changes here, or the build fails, it opens an issue instead and tries again
every day.

## Going back to HiBy OS

- **Sonix works:** put the stock firmware on the card as `ap80max.upt` and use
  *Settings > System > Update firmware > From SD card*.
- **Sonix does not start** (the player keeps restarting): put the stock
  firmware on the card as `ap80max.upt` **and** an empty file named
  `restore-firmware.txt`, then switch the player on. Before Sonix is started,
  the launcher sees both files, deletes `restore-firmware.txt` and reboots into
  the recovery system, which flashes `ap80max.upt`.

## Differences from the SD card build

- Tidal and Qobuz: the SD build reads their app keys out of HiBy's player,
  which is no longer on the device. `hiby_player` (from the owner's own
  firmware file) in the root of the card is copied to
  `/usr/data/sonix/hiby_player` at start-up, and the keys are read from that
  copy instead (hibykeys.h). It is checked to be a MIPS executable first. It is
  never put into a firmware image or a release. "Set up Qobuz & Tidal" on the
  Qobuz/Tidal pages makes the same copy from Hidizs's own firmware download
  (src/gui/streaming/hibysetup.c, src/system/streaming/hibyfw.c: ISO 9660,
  squashfs, LZO, read with HTTP Range requests); a `hiby-firmware.upt` on the
  card is used the same way. The build checks the extractor against the stock
  firmware.
- Your own keys file: `streaming-keys.ini` in the root of the card (format as in
  BUILD.md) is copied to `/usr/data/sonix/streaming-keys.ini` by the launcher,
  before Sonix starts, and read from there before the firmware's own file.
  `hiby_player` is copied the same way. A card that only turns up later gets
  them copied by the extras worker, which asks for a restart.
- "Update Sonix" (the SD package updater) is replaced by firmware updates.
- A custom boot logo is not shown: the stock boot script is kept, which only
  knows its own three logos.
- No Rockbox boot menu.

## Building

`.github/workflows/internal-firmware.yml` builds everything on GitHub
(*Actions > Build internal firmware > Run workflow*). By hand, on Linux:

```
cd sonix-player && make -j8 target INTERNAL=1 && cd ..
sudo ./ap80/make_internal_upt.sh ap80max-stock.upt 2.0.8.1
```

`make_internal_upt.sh` checks that the binary is the internal build, that the
firmware is the kind it was written against, and that the new system image fits
the 45 MiB partition, and stops otherwise.
