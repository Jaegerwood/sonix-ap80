# Sonix Player for the Hidizs AP80 Pro Max, installed in place of HiBy OS

[Sonix Player](https://github.com/Tartarus6/sonix-player), the open-source music
player, installed into the **Hidizs AP80 Pro Max** itself, the way Sonix is
installed on the HiBy R1: switch the player on and Sonix starts. No boot menu,
and nothing on the SD card that it needs to start.

It is built from [Fos4ity's AP80 Pro Max port](https://github.com/Fos4ity/sonix-ap80),
which runs Sonix from the SD card beside HiBy OS, and includes everything that
port has; new versions of it are built and published here automatically. What
that is, with screenshots, is in **[INCLUDED.md](INCLUDED.md)**. What this fork
adds is the installation: this page.

**Only for the AP80 Pro Max.** Not for the AP80, AP80 Pro or AP80 Pro-X.

> [!CAUTION]
> **Use at your own risk.** This is a hobby project, tested on one player.
> Installing it replaces the player's firmware and can leave the player unable
> to start. There is **no warranty**, and nobody involved is **responsible for
> any damage** to your device, your data or anything else. Keep a copy of the
> stock firmware, and read [Going back to HiBy OS](#going-back-to-hiby-os) before you start.

## What you need

- A **Hidizs AP80 Pro Max**, charged, still running HiBy OS for the first install.
- A **microSD card** formatted FAT32 or exFAT (the one with your music is fine:
  nothing on it is deleted), a card reader and a computer.
- From the latest [release](https://github.com/Jaegerwood/sonix-ap80/releases):
  `ap80max.upt` and `sonix-ap80-extras.zip`.
- **Wi-Fi** for Qobuz and Tidal set-up and for updates (optional; both can be
  done from the card instead).

## Install

1. **Download the stock firmware** for the AP80 PRO MAX from the
   [Hidizs Download Center](https://www.hidizs.net/pages/download-center) and
   keep it on your computer: it is your way back (see
   [Going back to HiBy OS](#going-back-to-hiby-os)), and it is also the
   `hiby-firmware.upt` for setting up Qobuz and Tidal without Wi-Fi.
2. **Flash Sonix.** Copy `ap80max.upt` to the root of the card. In HiBy OS go to
   *System Settings > Firmware Update > via SD Card > Update System Firmware > OK*.
   The player shows HiBy's upgrade screen, restarts, and starts Sonix. Delete
   `ap80max.upt` from the card afterwards.
3. **Install the extras** (icon packs and extra fonts). Unzip
   `sonix-ap80-extras.zip` to the root of the card, so that there is a
   `sonix-extras` folder on it, and start the player with the card in. Sonix
   says *Installing Sonix extras from the card...* and then *Sonix extras
   installed*. They stay in the player; delete the folder from the card.
4. **Set up Qobuz and Tidal** (optional). Connect to Wi-Fi, open *Streaming >
   Qobuz* (or Tidal) and press *Set up Qobuz & Tidal*. Sonix fetches what it
   needs and asks to restart once. No Wi-Fi? See
   [Streaming services](#streaming-services).

That is all. The player now starts straight into Sonix, with or without a card.

## What goes on the SD card

**Nothing is needed on the card for Sonix to run.** After installing, the card
only has to hold your music. Everything else is a file you put there once, for
one job, and delete afterwards:

| on the card (root) | what for | when | afterwards |
|---|---|---|---|
| `ap80max.upt` | installing or updating Sonix from the card | install, or *Update firmware > From SD card* | delete |
| `sonix-extras/` | icon packs and extra fonts | once, and again after a factory reset | delete |
| `hiby-firmware.upt` | Qobuz and Tidal set-up without Wi-Fi | once, and again after a factory reset | delete, or leave it: it is used only when the set-up is missing |
| `streaming-keys.ini` | your own keys for Last.fm and YouTube Music sign-in (and Podcast Index, if you want it for podcast search) | once, and again after a factory reset | delete, keep a copy on your computer |
| your music, audiobooks, playlists | listening | always | |
| `.local/` (hidden) | Sonix's library database, caches and log, made by Sonix | always | leave it |
| `ap80max.upt` + empty `restore-firmware.txt` | going back to HiBy OS when Sonix will not start | only then | |

The extras, `hiby-firmware.upt` and `streaming-keys.ini` are copied into the
player's own memory at start-up, so they work with any card from then on; a
file is copied again only when a card has a different one. *Update firmware >
Via internet* also leaves the `ap80max.upt` it downloaded on the card; delete it
once the update is done.

## Using it

Cards can be swapped whenever you like. Settings, sign-ins, the extras and your
streaming keys are kept in the player's own memory, not on the card. A card in
the player shows up as a drive on a computer over USB.

### Streaming services

| service | what it needs |
|---|---|
| Internet radio, podcasts, YouTube Music (no account) | Wi-Fi only |
| ListenBrainz | your ListenBrainz token, typed in on the player |
| Qobuz, Tidal | *Set up Qobuz & Tidal* once (below), and a subscription |
| Last.fm | your own API keys, then sign in with the QR code on the player |
| YouTube Music sign-in | your own keys in `streaming-keys.ini` |
| Podcast search through Podcast Index instead of Apple | optional: your own keys in `streaming-keys.ini` |

**Qobuz and Tidal.** They only talk to registered apps, and the registered app
on this player is HiBy's own player program, which Sonix replaces. So Sonix
takes a copy of that program out of Hidizs's own firmware for this player and
reads the keys from it. Do it one of two ways:

- **Over Wi-Fi:** connect to Wi-Fi, open *Streaming > Qobuz* or *Streaming >
  Tidal*, and press *Set up Qobuz & Tidal*. Sonix downloads only the part of the
  firmware it needs (a few MB) from Hidizs's own download, and asks to restart.
- **From the card:** download the AP80 PRO MAX firmware from the
  [Hidizs Download Center](https://www.hidizs.net/pages/download-center), copy
  its `ap80max.upt` to the root of the card renamed to `hiby-firmware.upt`, and
  start the player. Sonix says *Setting up Qobuz and Tidal from the card...* and
  asks to restart.

After the restart, sign in. The copy (about 5.6 MB) stays in the player's memory
until a factory reset, and never leaves it: it is not part of any release here.
Qobuz has been tried this way; Tidal works the same way but has not been tried yet.
(If you already have `usr/bin/hiby_player` from the firmware, putting it in the
root of the card as `hiby_player` works too.)

**Your own keys: `streaming-keys.ini`.** A text file with a section for each
service you have keys for:

```ini
[lastfm]
api_key = your 32-character API key
api_secret = your 32-character shared secret

[podcast]
api_key = ...
api_secret = ...

[youtube]
client_id = ...
client_secret = ...
```

- Put in only the sections you have real keys for, and delete the rest. A
  section with example values, such as `your_qobuz_app_id`, is used as if it
  were real and that service fails (Qobuz says *invalid app_id*).
- A `[qobuz]` (`app_id`, `app_secret`) or `[tidal]` (`client_id`,
  `client_secret`) section wins over the keys in `hiby_player`. Leave them out
  unless you have keys of your own.
- To change it later, put the whole new file on the card: the copy in the player
  is replaced by it, so a file without a section switches that service off.
- Last.fm keys are free from [last.fm/api](https://www.last.fm/api/account/create).
  Keep them after signing in with the QR code: every scrobble is signed with
  them. They can also be typed in on the player (*Streaming > Last.fm*).
- For a YouTube Music sign-in see [ap80/BUILD.md](ap80/BUILD.md#streaming-keys);
  a template is in
  [`streaming-keys.ini.example`](ap80/sdcard/sonix-resource-overlay/components/streaming-keys.ini.example).
- Do not share the filled-in file or put it on GitHub.

### What is where in the player

| | where | size |
|---|---|---|
| Sonix, its fonts, languages and skins | the system partition (45 MiB) | about 43 MiB |
| icon packs and extra fonts | the player's memory, `/usr/data/sonix/extras` | about 16 MiB |
| settings and sign-ins | the player's memory, `/usr/data` | small |
| your `streaming-keys.ini` and `hiby_player` copies | the player's memory, `/usr/data/sonix` | about 5.6 MB |

The extras do not fit in the system partition beside the rest, which is why they
are installed separately. A factory reset in Sonix clears the player's memory,
the extras included: put the `sonix-extras` folder on a card again afterwards. A
`sonix-extras` folder with a different `VERSION` replaces the installed extras.

### Not in this version

- **NOS and DAC DRE.** Sonix shows them on players whose DAC has them; the
  AP80 Pro Max's ESS ES9219 does not.
- **A custom boot logo.** The player keeps its own start-up picture.
- **HiBy OS, and a menu to choose it at start-up.** Sonix is the only system on
  the player.

## Updates

*Settings > System > Update firmware > Via internet* asks this repository's
[releases](https://github.com/Jaegerwood/sonix-ap80/releases) for a newer
`ap80max.upt`, downloads it to the card, checks it and flashes it, so keep a card
in the player for this. *From SD card* flashes an `ap80max.upt` you put on the
card yourself. Updates keep your settings, sign-ins, the extras and your
streaming files.

Since 2.1.2.2 the player also looks for a new version by itself, once a day while
the screen is on and Wi-Fi is connected, and tells you when there is one. *Later*
hides that version. The switch is *Settings > System > Check for updates
automatically*.

Unfinished versions are published now and then as pre-releases. The player only
offers them with *Offer test builds* on in Developer options (see
[below](#if-something-goes-wrong) for how to show those). They may have faults.
Switching it off stops new test builds from being offered; the one installed
stays until a higher public version comes out, or until you flash a public
`ap80max.upt` with *From SD card*.

New versions of the [original port](https://github.com/Fos4ity/sonix-ap80) come
by themselves: once a day a job here looks for a new release there (for example
`ap80-v2.0.9`), builds it and publishes it as `v2.0.9.1`.

## Factory reset

*Settings > System > Factory reset* erases everything Sonix keeps in the
player: settings, Wi-Fi networks, Bluetooth pairings, sign-ins, the extras, the
Qobuz and Tidal set-up and your keys. The card is not touched, even when it is
in the player. Afterwards, start with the card in to reinstall the extras, and
press *Set up Qobuz & Tidal* again (or keep `hiby-firmware.upt` on the card and
it happens by itself).

## If something goes wrong

- **Sonix misbehaves:** turn on its log and send it with your report. The log is
  off by default: in *Settings > System > About* tap *Build number* five times
  to show *Developer options* at the end of *Settings*, then switch on *Log to
  microSD* there. It is written to
  `.local/sonix_player.log` on the card (a hidden folder) and overwritten at
  every start, so copy it right after the problem happens. Sonix does not write
  your streaming keys to it.
- **Qobuz or Tidal says *invalid app_id*:** `streaming-keys.ini` has a `[qobuz]`
  or `[tidal]` section with example values; delete it, put the file on the card
  again and restart.
- ***Set up Qobuz & Tidal* fails:** check Wi-Fi and try again, or use the
  `hiby-firmware.upt` way above. If Hidizs moves its download, the button stops
  working until an update here points it to the new place; the card way still
  works.
- **The card is not found, the battery shows `--%` and USB does nothing,
  all at once:** the power chip is stuck, and an ordinary restart does not
  reset it. Hold the power button for about 15 seconds, until the player is
  fully off, wait a minute and switch it on again.
- **The icon packs or extra fonts are missing:** put the `sonix-extras` folder
  from `sonix-ap80-extras.zip` on the card and start the player with it (see
  [Install](#install), step 3).

## Going back to HiBy OS

You need a stock firmware file for the AP80 Pro Max, named `ap80max.upt` in the
root of the card: the original from [Hidizs](https://www.hidizs.net), or the file
you flashed before Sonix.

- **Sonix works:** *Settings > System > Update firmware > From SD card*.
- **Sonix does not start** (the player keeps restarting): also put an empty file
  named `restore-firmware.txt` in the root of the card and switch the player on.
  Before Sonix starts, the player sees both files, deletes `restore-firmware.txt`
  and flashes `ap80max.upt` through its recovery system. (Not yet tried on a
  player.)

## Versions of this internal install

These are the releases of this fork itself, numbered after the original port's
version they are built on (2.0.8) plus a fourth number.

- **2.0.8.1**: Sonix installed in the player's memory in place of HiBy OS,
  flashed like any firmware update and updated from this repository's releases
  (*Update firmware > Via internet*).
- **2.0.8.2**: your own `streaming-keys.ini` is read from the root of the card.
- **2.0.8.3**: Qobuz and Tidal can take their keys from a copy of HiBy's player
  (`hiby_player`) on the card.
- **2.0.8.4**: the keys file and the player copy are picked up on the first
  start, not only after a second restart.
- **2.0.8.5**: *Set up Qobuz & Tidal*: one button fetches what Qobuz and Tidal
  need from Hidizs's own firmware over Wi-Fi, or from `hiby-firmware.upt` on
  the card.
- **2.0.8.6**: fix: *Set up Qobuz & Tidal* over Wi-Fi stopped with *The firmware
  file is cut short*.
- **2.0.8.7**: a factory reset no longer touches the card, even when it is
  inside; the card's mount folder is put back after a reset; a card put in
  after the player has started now shows up as a drive on a PC.
- **2.0.8.8**: Last.fm sign-in: the screen stays on while the QR code is shown,
  and when no code arrives it says why (from Tartarus6 and CookieCaptainD's
  Sonix Player). A weekly check here warns when Hidizs's download moves.
- **2.0.8.9**: updates now come from `Jaegerwood/sonix-ap80`, this repository's
  new name. Older versions still find them through GitHub's redirect from the
  old name; update once to stop depending on it.
- **2.0.8.10**: *Music > NOS* and *Music > DAC DRE* are gone on this player:
  they came from players with a Cirrus Logic CS43198 DAC, and the AP80 Pro Max's
  ESS ES9219 has neither, so the switches did nothing. *Music > Filters* stays
  (the four choices do switch the ES9219's filter) but no longer says the
  filters are the CS43198's. *DSD gain compensation* works on the ES9219 and
  stays.
- **2.0.8.11**: *Music > Filters* offers the ES9219's two real filters, *Fast
  roll-off, linear phase* (the factory setting) and *Fast roll-off, hybrid*.
  The four choices before all selected the same filter: the chip has only these
  two (its datasheet's `FILTER_SHAPE` values 000 and 110), and Hidizs's own
  firmware also switches between just these two, under three names.
- **2.1.0.1**: everything in the original port's 2.1: listening statistics,
  Discover, star ratings, the Cover player, audiobook chapters, no more cut-off
  track starts on the DAC, gapless on by default, and more (see
  [INCLUDED.md](INCLUDED.md#changes-in-each-version-of-the-original-port)).
  Discover sends the names of your most played artists to Deezer, and only
  when you open it ([what each online feature sends](INCLUDED.md#online-services-and-your-privacy)).
  Your filter choice starts again at *Fast roll-off, linear phase*: 2.1 keeps
  the ES9219's filter under a setting of its own.
- **2.1.1.1**: the original port's 2.1.1 fixes. A wired headset remote no
  longer moves the music back by itself (holding a button seeks until you let
  go), MP3 audiobooks with several chapters get the right chapter times, and
  USB-C headphones keep the sound when Bluetooth headphones disconnect. 2.1.1
  also took two fixes from this build: USB sharing for a card put in after
  start-up, and the datasheet filter names.
- **2.1.2.1**: the original port's 2.1.2: the SD card check, a level meter on
  Now Playing, Bluetooth fixes, album covers online, more lyrics sources, and
  the power-off timer.
- **2.1.2.2**: new features of this build's own choosing, on top of 2.1.2: any
  number of playlists imported from the card, a notice when new firmware is out,
  podcast *Search* and *Trending* without a key, podcast episodes behind long
  redirects, tap the artist in Now Playing, play counts in *Most played*, album
  years and sorting by year, a noise generator with a sleep timer, and a
  stopwatch. Details in
  [INCLUDED.md](INCLUDED.md#added-in-this-build). Podcast searches now go to
  Apple unless you have put a Podcast Index key on the card.
- **2.1.3.1**: the original port's 2.1.3: YouTube Music that plays more
  reliably, a volume to start with, a clock screensaver, single tracks, folders
  as playlists, and an optional power sound. It also fixes the noise generator,
  which could not play on the AP80 Pro Max in 2.1.2.2 (*Couldn't play noise*):
  the player's audio driver refused the buffer size it asked for.

The original port's own versions, and what each one brought, are listed in
[INCLUDED.md](INCLUDED.md#changes-in-each-version-of-the-original-port).

## How it works

```
power on
   └── HiBy's kernel and drivers, unchanged
         └── sonix_player.sh            in place of HiBy's player
               ├── ap80max.upt + restore-firmware.txt on the card?
               │     └── yes: flash it through the recovery system
               └── Sonix (/usr/bin/sonix_player)
                     └── sonix-extras/ on the card with a new VERSION?
                           └── yes: copy it to /usr/data/sonix/extras
```

The firmware is HiBy's own update file with the player swapped:
[`ap80/make_internal_upt.sh`](ap80/make_internal_upt.sh) takes a stock
`ap80max.upt`, removes HiBy's player and its interface, puts Sonix and its
resources in their place, and packs the update file again. The kernel, the
drivers and the recovery system are HiBy's, untouched.

This repository holds **source code and scripts only**, no firmware. The ready-made
files are on the [Releases](https://github.com/Jaegerwood/sonix-ap80/releases) page; they are built by GitHub from this
repository, which downloads the stock firmware while it builds.

## Build it yourself

GitHub builds it for you: fork this repository, then *Actions > Build internal
firmware > Run workflow* with a version such as `2.0.8.2`, and tick *release* to
publish it. A push to `internal-install` makes a test build (version
`0.0.<run>`), which you download from the run's page.

By hand, on a Linux PC (or WSL on Windows); the first build takes a while, most
of it the compiler building itself:

```
git clone https://github.com/Jaegerwood/sonix-ap80.git
cd sonix-ap80/sonix-player
make -j8 target INTERNAL=1
cd ..
sudo ./ap80/make_internal_upt.sh ap80max-stock.upt 2.0.8.2
```

You supply the stock firmware file. The script checks that Sonix was built with
`INTERNAL=1`, that the firmware is the kind it knows, and that the result fits the
45 MiB system partition, and stops otherwise. The results are in
`ap80/out-internal/`. More in [ap80/INTERNAL.md](ap80/INTERNAL.md) and
[ap80/BUILD.md](ap80/BUILD.md).

Everything here is provided **as is, with no warranty**, as the GPL says.

## What is in this repository

| Where | What |
|---|---|
| `sonix-player/` | Sonix Player source with the AP80 changes |
| `ap80/make_internal_upt.sh` | Builds the firmware with Sonix in place of HiBy OS, and the extras package |
| `ap80/INTERNAL.md` | Details of this version |
| `INCLUDED.md` | The features this build includes and where they come from |
| `FEATURES.md`, `README.sonix.md` | The original port's feature list and Sonix's own README |
| `ap80/sdcard/sonix-resource-overlay/` | The AP80's resources: skins, icon packs, fonts |
| `.github/workflows/internal-firmware.yml` | Builds and publishes the firmware |
| `.github/workflows/follow-upstream.yml` | Picks up new versions of the original port every day |
| `.github/workflows/check-hiby-download.yml` | Checks every week that *Set up Qobuz & Tidal* can still fetch Hidizs's firmware |
| `ap80/tools/` | Scripts that generated the Not a Thing icon tiles and the Doto font variant |
| `ap80/bootloader/`, `ap80/make_upt.sh`, `ap80/make_sdcard.sh`, `ap80/sdcard/sonix.sh`, `ap80/BUILD.md` | From the original port's SD card version; not used by this one |
| `docs/`, `tools/`, `screenshots/`, `scripts/` | Notes, host tests and pictures that came with the merged Sonix forks and upstream's language check |

## Credits

The player is [Sonix Player](https://github.com/Tartarus6/sonix-player) by
Tartarus6, started by Jepl4r / M4ttia; the AP80 Pro Max port is
[Fos4ity's](https://github.com/Fos4ity/sonix-ap80); the idea of installing Sonix
in place of HiBy OS comes from Sonix's own `sonix-packer/`, and the update-file
repacking from Rockbox's `r1_patcher`. Everything else in this build, with its
authors and licences, is credited in [INCLUDED.md](INCLUDED.md#credits).

Not affiliated with Hidizs, HiBy, Rockbox, Google or the Sonix authors.
All product names belong to their owners.

## Support

The AP80 Pro Max port is the work of Fos4ity. If it is useful to you, you can
[buy them a coffee](https://buymeacoffee.com/Fos4). It is entirely optional.

The player itself is the work of the Sonix authors. If you like Sonix, please
support them too: [Ko-fi of the original author](https://ko-fi.com/m4ttia59438),
and see the [upstream project](https://github.com/Tartarus6/sonix-player).

## Licence

GPL v3, the same as Sonix Player, see [LICENSE](LICENSE). The parts taken from
Rockbox are GPL v2 *or later*, which allows using them under v3. The files left
from the SD card version's boot menu (`ap80/bootloader/`, `ap80/make_upt.sh`) stay
GPL v2 or later, like the Rockbox files they change.
