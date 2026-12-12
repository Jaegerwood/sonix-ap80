# Sonix Player for the Hidizs AP80 Pro Max, installed in place of HiBy OS

https://github.com/user-attachments/assets/0696cef4-4f2b-4466-b268-2802ee65116c

[Sonix Player](https://github.com/Tartarus6/sonix-player), the modern open-source
music player, on the **Hidizs AP80 Pro Max**, installed into the player itself
the way Sonix is installed on the HiBy R1: switch the player on and Sonix starts.
No boot menu, nothing to keep on the SD card, and any card works.

It is built from [Fos4ity's AP80 Pro Max port](https://github.com/Fos4ity/sonix-ap80),
which runs Sonix from the SD card beside HiBy OS, and has everything that port
adds: the 360x640 screen, Rockbox DSP effects, PEQdB targets for AutoEq, skins
(Mosaic, Not a Thing, Glass and more), fonts and icon packs, YouTube Music,
Navidrome, Audiobookshelf, a Game Boy emulator and a working USB DAC mode. New
versions of that port are built and published here automatically.

**Only for the AP80 Pro Max.** Not for the AP80, AP80 Pro or AP80 Pro-X.

> [!CAUTION]
> **Use at your own risk.** This is a hobby project, tested on one player.
> Installing it replaces the player's firmware and can leave the player unable
> to start. There is **no warranty**, and nobody involved is **responsible for
> any damage** to your device, your data or anything else. Keep a copy of the
> stock firmware, and read [Going back to HiBy OS](#going-back-to-hiby-os) before you start.

| Home | Rockbox DSP | AutoEQ targets | YouTube Music |
|:---:|:---:|:---:|:---:|
| ![Home screen](ap80/screenshots/home.png) | ![Rockbox DSP](ap80/screenshots/rockbox-dsp.png) | ![AutoEQ target list, targets from AutoEq and PEQdB](ap80/screenshots/autoeq-targets.png) | ![YouTube Music](ap80/screenshots/ytm.png) |

| Not a Thing skin | Not a Thing Light skin | Glass skin | Mosaic skin |
|:---:|:---:|:---:|:---:|
| ![Not a Thing skin](ap80/screenshots/nothing-home.png) | ![Not a Thing Light skin](ap80/screenshots/nothing-light.png) | ![Glass skin](ap80/screenshots/glass-home.png) | ![Mosaic skin with flat square tiles](ap80/screenshots/mosaic-tiles.png) |

| Icon packs and fonts | Whole skin | More accent colours |
|:---:|:---:|:---:|
| ![Phosphor icons, Comfortaa font](ap80/screenshots/phosphor.png) | ![Appearance page with the Not a Thing theme and the Whole skin switch](ap80/screenshots/whole-skin.png) | ![Accent colour card with all 36 colours](ap80/screenshots/more-colours.png) |

Screenshots come from the PC simulator at the AP80's resolution (360x640), version 2.0.7.

## Install

You need the player, a microSD card, a card reader and a computer. Download
`ap80max.upt` and `sonix-ap80-extras.zip` from the latest [release](https://github.com/robrogers/sonix-ap80/releases).

1. **Charge the player** and keep a copy of your current firmware file, so you
   can go back (see [Going back to HiBy OS](#going-back-to-hiby-os)).
2. **Flash Sonix.** Copy `ap80max.upt` to the root of the card. In HiBy OS go to
   *System Settings > Firmware Update > via SD Card > Update System Firmware > OK*.
   The player shows HiBy's upgrade screen, restarts, and starts Sonix. Delete
   `ap80max.upt` from the card afterwards.
3. **Install the extras** (icon packs and extra fonts). Unzip
   `sonix-ap80-extras.zip` to the root of a card, so that there is a
   `sonix-extras` folder on it, and start the player with that card. Sonix says
   *Installing Sonix extras from the card...* and then *Sonix extras installed*.
   They are kept in the player from then on; delete the folder from the card if
   you like.
4. **Set up Qobuz and Tidal (optional).** Connect to Wi-Fi, open *Streaming >
   Qobuz* (or Tidal) and press *Set up Qobuz & Tidal*. Sonix does the rest and
   restarts once. See [Streaming services](#streaming-services), also for
   Last.fm and the other services that need keys.

Your music and other files on the card are not touched.

## Using it

The player starts straight into Sonix, with or without a card. Cards can be
swapped whenever the player is off, and Sonix picks up the music on the new one.

Sonix keeps its settings, sign-ins, the extras and your streaming keys in the
player's own memory, not on the card.

### Streaming services

| service | what it needs |
|---|---|
| Internet radio, YouTube Music (no account) | Wi-Fi only |
| ListenBrainz | your ListenBrainz token, typed in on the player |
| Qobuz, Tidal | *Set up Qobuz & Tidal* once (below), and a subscription |
| Last.fm | your own API keys, then sign in with the QR code on the player |
| Podcast search, YouTube Music sign-in | your own keys in `streaming-keys.ini` |

Qobuz has been tried on a player this way; Tidal works the same way but has not
been tried yet.

**Qobuz and Tidal: *Set up Qobuz & Tidal*.** Qobuz and Tidal only talk to
registered applications, and the one on this player is HiBy's own player
program, which Sonix replaces. So Sonix takes a copy of that program out of
Hidizs's own firmware for this player, and reads the keys from it:

- **Over Wi-Fi (easiest):** connect to Wi-Fi, open *Streaming > Qobuz* or
  *Streaming > Tidal*, and press *Set up Qobuz & Tidal*. Sonix fetches only the
  part of the firmware it needs (a few MB) from Hidizs's own download, keeps the
  program, and asks to restart. After the restart, sign in.
- **Without Wi-Fi:** download the AP80 PRO MAX firmware from the
  [Hidizs Download Center](https://www.hidizs.net/pages/download-center), copy
  its `ap80max.upt` to the root of the card, rename it `hiby-firmware.upt`, and
  start the player. Sonix says *Setting up Qobuz and Tidal from the card...* and
  then asks to restart. Delete the file from the card afterwards.

Either way it is done once: the copy stays in the player's memory (about 5.6 MB),
with any card, until a factory reset. The keys are read from it at every start
and kept in memory only. The copy never leaves your player: it is not part of any
firmware or release here.

If you already have the program itself (`usr/bin/hiby_player` from the firmware),
putting it in the root of the card as `hiby_player` works too.

**How files on the card get in.** `streaming-keys.ini` and `hiby_player` go in
the root of the card, not in a folder; restart the player. Before Sonix starts,
the player copies them into its own memory, and Sonix uses them with any card
from then on. You can delete them from the card afterwards: the player keeps its
copy, and replaces it only when it finds a different file on a card. A factory
reset clears the copies; put the files on a card again after one, and keep a copy
of your `streaming-keys.ini` on your computer.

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

### What is where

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

- **Tidal and Qobuz without setup.** The SD card version reads their keys from
  HiBy's own player, which Sonix replaces; here you give it a copy once (see
  [Streaming services](#streaming-services)).
- **A custom boot logo.** The player keeps its own start-up picture.
- **HiBy OS, and a menu to choose it at start-up.** Sonix is the only system on
  the player.

## Updates

*Settings > System > Update firmware > Via internet* asks this repository's
[releases](https://github.com/robrogers/sonix-ap80/releases) for a newer `ap80max.upt`, downloads it, checks its SHA-256
and flashes it. *From SD card* flashes an `ap80max.upt` you put on the card.
Updates keep your settings, sign-ins, the extras and your streaming files.

New versions of the [original port](https://github.com/Fos4ity/sonix-ap80) come
by themselves: once a day a job here looks for a new release there (for
example `ap80-v2.0.9`), builds it and publishes it as `v2.0.9.1`. If that does not
work out by itself, it opens an issue in this repository instead.

## If something goes wrong

- **Sonix misbehaves:** turn on its log and send it with your report. The log is
  off by default: in *Settings > System* tap *Build number* five times to turn
  on Developer options, then switch on *Log to microSD* there. It is written to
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

## What you get

Everything Sonix already does is described in [FEATURES.md](FEATURES.md) and in the
original [README](README.sonix.md). On top of that:

- **Hidizs AP80 Pro Max support.** The 360x640 screen, the buttons and the
  scroll wheel, and Sonix installed in place of HiBy OS.
- **Rockbox DSP.** Rockbox's sound effects inside Sonix: perceptual bass enhancement
  (PBE), bass and treble, auditory fatigue reduction and Haas surround.
  *Music > gear icon > Rockbox DSP.*
- **PEQdB targets for AutoEq.** Downloaded headphone corrections can be re-targeted
  from AutoEq's own target to any curve [PEQdB](https://peqdb.com/) lists in its studio:
  Diamond and Diamond β, PEQdB Ultra and HiFi, HiFiEndgame to MKV, Harman MoA 2025,
  IEF Preference 2025, JM-1, Moondrop VDSF, Knowles, KEMAR KB50xx, older Harman
  curves and plain diffuse field. *PEQ > gear icon > AutoEQ target.*
- **Bit-perfect in the control centre.** A button for the bit-perfect switch;
  add it in *Settings > Control centre*.
- **Skins.** Colour skins in the simple `.theme` format used by
  [Compas player](https://github.com/Starnished66/compas-player), with an
  optional accent colour. 27 are included: Mosaic, Mosaic Light, Not a Thing,
  Not a Thing Light, Glass and Glass Light made for this port, and 21 from
  Compas player (Arctic Glass, Game Boy, Terminal...). With the *Whole skin*
  switch on, Mosaic, Not a Thing and Glass change more than the colours: icons,
  font, Now Playing screen or control centre, depending on the skin.
  *Settings > Appearance.*
- **Accent colours.** 36 ready-made colours, plus hue and saturation sliders
  for any other. *Settings > Appearance > Accent colour.*
- **Fonts and icon packs.** 14 fonts and 8 icon packs to choose from, with previews
  (installed once from the extras package, see [Install](#install)).
- **YouTube Music.** Search, albums, artists, playlists and playback, with no
  account: Wi-Fi is all it needs. The catalogue follows the language you pick in
  Sonix (English: US). Signing in (likes, your playlists) needs your own Google
  OAuth client, see [ap80/BUILD.md](ap80/BUILD.md#streaming-keys); without one
  there is no sign-in button.
- **Small fixes for the narrow screen**: scrolling labels, Flappy Bird, the top bar.
- **USB DAC mode** that plays from a Windows computer, with the equaliser and
  PEQ applied if you want.
- **Game Boy emulator** (Gearboy) that fills the 360-pixel screen.
- **Energy Saver**, smooth page animations, synced lyrics on every Now Playing
  screen, auto sleep timer, Last.fm and ListenBrainz scrobbling.

## What changed in each version

These are the versions of the [original SD card port](https://github.com/Fos4ity/sonix-ap80);
the newest is at the bottom. Later versions are listed in the original port's
[releases](https://github.com/Fos4ity/sonix-ap80/releases), and each one arrives
here as a release of its own (see [Updates](#updates)). Items that only
concerned its boot menu are left out.

New in 1.6, taken from other Sonix forks (see Credits):

- **ListenBrainz scrobbling** (from upstream Sonix). Last.fm stays available here
  for anyone with their own keys (see 1.9 for the guide on the player).
- **True crossfade** between tracks, up to 12 seconds. *Music > Crossfade and gapless.*
- **Colour themes, any accent colour and wallpapers** from SonixOS HUE: ready-made
  palettes, hue and saturation sliders, a wallpaper from the card, and pages for how
  the player and the menus are drawn (layouts, cover double-tap, card style).
  *Appearance.* The skins, fonts and icon packs above are all still there.
- **Audiobookshelf**: browse your server, download books to the card, progress
  synced back. **Navidrome / Subsonic**: browse, stream, playlists and an offline
  cache. Both under *Streaming*.
- **Smaller things**: A-Z index in long lists, hold a button to seek, stop after the
  current track, hidden Wi-Fi networks, the browser remembers its folder, the date
  on the lock screen, a question before adding a track to a playlist twice, and a
  fix for clipping in MSEB's extended bass.

New in 1.7:

- **Rearrange the tiles.** Hold a tile for half a second and carry it to a new
  place, on the main menu, More, Wireless, Streaming, Audiobooks and Music. The
  order is remembered.
- **Appearance, tidied up.** Four groups: theme and colours, font and icons,
  interface, wallpaper and start screen. Colour themes and skins are one list
  now, stepped through with the arrows on the theme card or picked from
  *Theme selector*. Settings that used to be on two pages are on one.
- **Rockbox DSP in the control centre.** An optional button: tap switches the
  effects on and off, hold opens their page. *Settings > Control centre* is
  where buttons are added and removed, with a double tap on a row.
- **Icon packs filled in.** Every pack now covers every icon it should (the
  metronome in Not a Thing, the Navidrome tile everywhere), and *Monochrome menu
  icons* draws properly with every pack.
- **Fixes**: the Streaming page scrolls, so its seventh tile (Navidrome) can be
  reached, and the clock no longer shows twice after its position is changed.

New in 1.8:

- **Qobuz and Tidal without a keys file**, read from HiBy's own player. That
  player is no longer on the device once Sonix replaces HiBy OS, so here they
  need keys of your own here (see [Not in this version](#not-in-this-version)).
- **Eighteen more AutoEQ targets** from PEQdB, picked from a list, and a
  **bit-perfect button** for the control centre.
- **Faster start.** An icon pack is decoded once and kept on the card, and the
  on-screen keyboards are built when first opened instead of all at startup.

New in 1.9:

- **Last.fm, with a guide on the player.** A Last.fm tile on the *Streaming*
  page. Without keys it opens a step-by-step guide made for the 360x640 screen:
  a QR code to Last.fm's API page, what to fill in, and a screen to type the
  API key and shared secret on the player. Last.fm starts at once and asks you
  to sign in. The keys are your own and stay on the player.
- **From upstream Sonix 1.3.3**: the length of every track in the library lists
  (shown after the next full scan), Norwegian and Ukrainian (with a Ukrainian
  keyboard), and a Hebrew font.

Also in 1.9, more from other Sonix forks (see Credits):

- **Album grid.** Albums, artists and playlists as a grid of covers, two, three
  or four to a line. *Settings > Music > Library > Cover grid* (since 2.0.1).

  | Two to a line | Three to a line |
  |:---:|:---:|
  | ![Album grid, two covers to a line](ap80/screenshots/album-grid-2.png) | ![Album grid, three covers to a line](ap80/screenshots/album-grid-3.png) |

- **Playlists from the card.** Use the `.m3u` files in the `Playlists` folder on
  the card as your playlists, read only. *Music > gear icon > Library.*
- **Last.fm sign-in with a QR code.** No password typed on the player: scan the
  code with your phone, allow access on Last.fm and press Done.
- **Lyrics: text size and timing.** The *Aa* button on the lyrics page makes the
  words larger or smaller, and moves synced lyrics 0.1 or 0.5 s sooner or later
  for the track playing; the correction is remembered for that track.
- **Auto sleep timer.** Between two times of your choice (at night, say) the
  sleep timer starts by itself. *Settings > Auto sleep timer.*
- **Whole skin.** A switch under the theme row in *Settings > Appearance*. On, a
  theme changes the whole look: colours, font and icons. Not a Thing gets its own
  font and icons, the Sonix themes bring back the original Sonix look. Off, a
  theme only changes the colours. On a theme that has colours only (the colour
  themes and most skins) the switch is greyed out. It replaces the old
  preset switch for that skin.
- **Fix**: `.m4b` audiobooks from some programs showed 0:00 and did not play.

New in 2.0:

| Mosaic, text look | Mosaic, tiles | Not a Thing turntable | Dotted control centre |
|:---:|:---:|:---:|:---:|
| ![Mosaic skin, text look: the menu as large words](ap80/screenshots/mosaic-text-look.png) | ![Mosaic skin with flat square tiles](ap80/screenshots/mosaic-tiles.png) | ![Not a Thing skin, turntable player](ap80/screenshots/turntable.png) | ![Not a Thing skin, dotted control centre](ap80/screenshots/dotted-control-centre.png) |

- **Mosaic, a new skin of our own.** Black (or white in Mosaic Light), flat
  square colour tiles, its own icon pack and font. Worn as a whole skin it also
  offers a **text look**: the menus become large thin words with the page's
  items in a line under each, rows lose their cards, albums show as a grid with
  a letter tile before each letter, and the player gets a layer of controls you
  pull up from the bottom. *Settings > Appearance > Whole skin options.*
- **Not a Thing: three players and a dotted control centre.** The skin's Now
  Playing page can be the usual one, a **turntable** whose record turns with the
  music, or a **cassette** with turning reels. The control centre can be drawn
  in dots to match the skin's dot font. *Settings > Appearance > Whole skin
  options.*
- **Whole skin options** on a page of their own, and putting a whole skin on is
  quicker: one repaint instead of several.
- **Smooth animations.** Pages glide in and out, and the cover comes forward when
  you pause. Drawing on the AP80 is faster in general: the screen is now sent to
  the panel on its own thread, so motion and touch no longer wait for it.
  *Settings > Appearance > Smooth animations* (on by default).
- **Lyrics work the same on every Now Playing page**: the usual player, the text
  look and the turntable and cassette. Every line follows the *Aa* text size,
  tapping a synced line jumps there, other lyrics can be searched for, and a
  track without lyrics offers to download them.
- **Energy Saver.** Turns Wi-Fi and Bluetooth off while nothing uses them; sound
  is unchanged. *Settings > Power*, or a button you can add to the control centre.
- **Game Boy emulator (Gearboy)** fills the AP80's 360-pixel screen, finds games
  and boot ROMs anywhere on the card, and plays zipped ROMs.
- **SonixOS start screen**, a new start screen style with the Sonix logo, and the
  start screen no longer flickers.
- **Shorter notes** under the settings in all 14 languages, and no settings that
  appeared on two pages.
- **Fix**: the text look's long names scroll instead of being cut off.

New in 2.0.1:

- **Game Boy Color games** no longer have gaps in the sound.
- **Game Boy grid filter** is thin and even on the 360-pixel screen.
- **Cover grid for artists too.** *Settings > Music > Library > Cover grid*
  is now one choice: Off, Albums, Artists or Both, with the number of covers
  per line below it.
- **Rockbox DSP: Restore default settings** at the bottom of the page puts
  every slider back where it started.

New in 2.0.2:

- **Fix**: the control centre showed an extra button for an unfinished
  feature, which pushed the other buttons out of their places.

New in 2.0.3:

- **Fix**: the time bar on the playing screen could get stuck at 0:00, or
  keep jumping back towards 0:00 while the music played on, until Sonix was
  restarted. It happened when the player missed the moment a seek button on
  a headphone cable remote was let go.

New in 2.0.4:

- **Fix**: the previous and next buttons were the wrong way round. The
  button by the LED is now next (hold to fast-forward) and the one under the
  volume wheel is previous (hold to rewind). If you had already swapped them
  yourself in *Settings > Buttons*, your setting is kept as it is.
- **Easier screenshots**: hold previous + next together. Volume up + power
  still works too. Screenshots must be turned on in *Settings > Buttons*.

New in 2.0.5:

- **Fix: USB DAC mode stayed silent with a Windows computer.** The player
  showed up as a sound output, but its page kept waiting for the computer and
  nothing played. It plays now.
- **Fix: every track listed twice, and "next" stopping the music.** This could
  happen after the SD card was taken away from Sonix and given back while it
  was running (for example around USB DAC mode). It no longer happens, and a
  library that already has the doubles repairs itself the first time the
  update starts. Favourites, play counts and the queue are kept.
- **Fix: audiobooks and podcasts** no longer crossfade like music, and the
  "Local book: not linked" label no longer sits over the cover.
- **Equaliser in USB DAC mode.** A switch on the USB DAC page applies the
  equaliser, PEQ and MSEB to what the computer plays, with buttons that open
  the equaliser and the PEQ. Not for DSD.
- **Auto power-off after 12, 24 or 48 hours**, next to the shorter times.
  *Settings > Power.*
- **Glass and Glass Light, two new skins.** Worn as a whole skin they bring a
  frosted glass Now Playing screen, a glass menu with thin line icons on a
  soft colour backdrop, and a glass control centre that shows all 16 buttons
  at once. Each of the three can be switched off in *Settings > Appearance >
  Whole skin options.*
- **Glass player with any skin.** *Settings > Music > Player style* has a
  fourth layout, Glass, that works with every theme.

New in 2.0.6:

- **Fix**: on the glass player and the glass control centre, a radio station
  that sends no track title showed the text "radio_title". It now reads
  "Radio", in your language.

New in 2.0.7:

- **36 ready-made accent colours.** *Settings > Appearance > Accent colour*
  now has a **More colours** button under the six circles. It opens 30 more
  colours (pinks, purples, blues, greens, yellows, oranges, earth tones and
  neutrals), so you can pick one with a single tap. The hue and saturation
  sliders are still there for any other colour.
- The Glass, Mosaic and Not a Thing skins have their own accent colour. While
  one of them is on, the accent colour card is faded and a short note says why.

New in 2.0.8:

- **Original player layouts are back.** *Settings > Music > Player style*
  offers Waveform and Alternative again, next to Standard, Square, Carousel
  and Glass.
- **Multi-disc albums are one album.** Albums named like "Album (CD1)" and
  "Album (CD2)", or kept in CD01 / CD02 folders, now show as one album with a
  heading for each disc. Your library is re-sorted once by itself, no rescan.
- **Find tags online.** On an album page tap the magnifier in the corner, or
  choose *Find tags online* in a track's menu. Sonix searches MusicBrainz,
  shows the albums it found and the new titles, and *Apply* fixes them. The
  fixes are kept in Sonix's library, so your music
  files are never changed; *Original tags* at the top of the results undoes
  them. Needs Wi-Fi.
- **Filter field in the lists.** Albums, artists and the other library lists
  have a field at the top: type a few letters to keep only the matching rows.
- **Natural sort**: "Track 2" now comes before "Track 10".
- **Standby time on a slider**, from 1 minute to 12 hours, plus a *Custom*
  field. *Settings > Power.*
- **YouTube Music plays sooner and more reliably.** A track starts while the
  rest is still downloading, tracks are no longer cut short or skipped, and
  Opus tracks no longer stop early. New: *Start mix* on a song (a radio of
  similar songs), and search finds official playlists.
- **Screensaver visualizer.** With the album cover as the screensaver you can
  add a moving spectrum, Neon or LED. *Settings > Screen > Screensaver >
  Visualizer.*
- **Bigger volume steps**: one press of a volume key can now change the
  volume by up to 10 percent (*Volume steps*).
- **Fix**: on the Music tiles page, swiping on the bottom strip scrolls the
  page first and opens Cover Flow only at the end of the page.
- **Screenshots only with the screen on**, so keys pressed together in a
  pocket no longer save black pictures to the card.

The YouTube Music, list filter, natural sort, standby slider and visualizer
work comes from other Sonix forks, by Triana Yulianto, CookieCaptainD and
mr-f0xx (see Credits). Your sign-ins, keys and settings are kept by the update.

### Versions of this internal install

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
files are on the [Releases](https://github.com/robrogers/sonix-ap80/releases) page; they are built by GitHub from this
repository, which downloads the stock firmware while it builds.

## Build it yourself

GitHub builds it for you: fork this repository, then *Actions > Build internal
firmware > Run workflow* with a version such as `2.0.8.2`, and tick *release* to
publish it. A push to `internal-install` makes a test build (version
`0.0.<run>`), which you download from the run's page.

By hand, on a Linux PC (or WSL on Windows); the first build takes a while, most
of it the compiler building itself:

```
git clone https://github.com/robrogers/sonix-ap80.git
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
| `ap80/sdcard/sonix-resource-overlay/` | The AP80's resources: skins, icon packs, fonts |
| `.github/workflows/internal-firmware.yml` | Builds and publishes the firmware |
| `.github/workflows/follow-upstream.yml` | Picks up new versions of the original port every day |
| `ap80/tools/` | Scripts that generated the Not a Thing icon tiles and the Doto font variant |
| `ap80/bootloader/`, `ap80/make_upt.sh`, `ap80/make_sdcard.sh`, `ap80/sdcard/sonix.sh`, `ap80/BUILD.md` | From the original port's SD card version; not used by this one |
| `docs/`, `tools/`, `screenshots/`, `scripts/` | Notes, host tests and pictures that came with the merged Sonix forks and upstream's language check |

## Credits: what we borrowed and from whom

This fork stands on other people's work. Thank you.

| What | From | Author(s) | Licence |
|---|---|---|---|
| The player itself | [Sonix Player](https://github.com/Tartarus6/sonix-player) | Tartarus6, started by Jepl4r / M4ttia | GPL v3 |
| The AP80 Pro Max port of Sonix | [Fos4ity/sonix-ap80](https://github.com/Fos4ity/sonix-ap80) | Fos4ity | GPL v3 |
| Installing Sonix in place of HiBy OS (the idea and the packer this one follows) | [Sonix Player](https://github.com/Tartarus6/sonix-player) `sonix-packer/` | the Sonix authors | GPL v3 |
| Firmware repacking (the update file's chunk format) | Rockbox, [`tools/r1_patcher/r1_patcher.sh`](https://github.com/Rockbox/rockbox/blob/master/tools/r1_patcher/r1_patcher.sh) | the Rockbox team | GPL v2 or later |
| Bass enhancement (PBE) | Rockbox, [`lib/rbcodec/dsp/pbe.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/pbe.c) | Chiwen Chang | GPL v2 or later |
| Auditory fatigue reduction | Rockbox, [`lib/rbcodec/dsp/afr.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/afr.c) | Chiwen Chang | GPL v2 or later |
| Haas surround | Rockbox, [`lib/rbcodec/dsp/surround.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/surround.c) | Chiwen Chang | GPL v2 or later |
| Bass / treble | Rockbox, [`lib/rbcodec/dsp/tone_controls.c`](https://github.com/Rockbox/rockbox/blob/master/lib/rbcodec/dsp/tone_controls.c) | Thom Johansen, Michael Sevakis | GPL v2 or later |
| Compiler toolchain | Rockbox, `rockboxdev.sh` (already used by Sonix) | the Rockbox team | GPL v2 or later |
| Crossfade, A-Z index, hold-to-seek, stop after track, hidden Wi-Fi, browser memory, lock screen date, duplicate prompt, MSEB fix, Navidrome / Subsonic | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) | CookieCaptainD | GPL v3 |
| Theme presets, accent hue and saturation, wallpapers, player and menu style pages | [SonixOS HUE](https://github.com/Xkalin1990/SonixOS-HUE) | Xkalin1990 | GPL v3 |
| Audiobookshelf | [Sonix Audiobooks](https://github.com/yetisoldier/sonix-audiobooks) | yetisoldier | GPL v3 |
| Equaliser and PEQ in USB DAC mode, auto power-off after 12 / 24 / 48 hours | Sonix Player pull requests 141 and 167 | CookieCaptainD | GPL v3 |
| Glass Now Playing screen and glass control centre (fitted here to the AP80's screen and turned into a skin) | Sonix Player pull requests 159 and 160 | David Charles | GPL v3 |
| Album grid | [jgancedo/sonix-player](https://github.com/jgancedo/sonix-player) (`feature/album-grid`) | Jaime Gancedo | GPL v3 |
| Playlists from the card's Playlists folder | [cbec-dev/sonix-player](https://github.com/cbec-dev/sonix-player) (`sd-playlists`) | cbec-dev | GPL v3 |
| Last.fm QR sign-in, auto sleep timer | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) (`feat/lastfm-token-auth`, `feat/issue-41-auto-sleep`) | CookieCaptainD | GPL v3 |
| Lyrics text size and per-track timing (idea, table, offset handling; rewritten here) | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| YouTube Music: playback starts from a prebuffer while the rest downloads, tracks no longer cut short or skipped, Opus early-stop fix, Start mix and official playlist search | [trianayulianto/sonix-ap80](https://github.com/trianayulianto/sonix-ap80) (fork of this port) | Triana Yulianto | GPL v3 |
| Search inside album and artist lists, natural sort ("Track 2" before "Track 10"), standby time on a slider (1 to 720 minutes) | [CookieCaptainD/sonix-player](https://github.com/CookieCaptainD/sonix-player) (`feat/search-filter-clean`, `feat/natural-sort-keys`, `fix/standby-custom-time-rebased`) | CookieCaptainD | GPL v3 |
| Screensaver spectrum visualizer (Neon and LED), larger volume key step | [mr-f0xx/sonix-player-tempotec-v1](https://github.com/mr-f0xx/sonix-player-tempotec-v1) | mr-f0xx | GPL v3 |
| `.m4b` files that showed 0:00 | [chrsgrhm/sonix-player](https://github.com/chrsgrhm/sonix-player) | Chris Graham | GPL v3 |
| Target curves for AutoEq (Diamond β, HiFiEndgame, PEQdB Ultra and the others in the list) | [PEQdB](https://peqdb.com/) studio; the curves' own authors are named there (Diamond: S. Chala, *An Optimized Headphone Target Response Curve*) | PEQdB and the authors of each curve | curve values only, as differences from AutoEq's target |
| AutoEq targets the differences are taken from | [AutoEq](https://github.com/jaakkopasanen/AutoEq) `targets/` | Jaakko Pasanen | curve values only |
| Headphone corrections | [AutoEq](https://github.com/jaakkopasanen/AutoEq) (already used by Sonix) | Jaakko Pasanen | MIT |
| Skin file format and 21 skins | [Compas player](https://github.com/Starnished66/compas-player) | Starnished66 and the Compas contributors | GPL v3 (format and `.theme` files, no code taken; see `themes/CREDITS.txt`) |
| Icons | [Lucide](https://lucide.dev), [Phosphor](https://phosphoricons.com), [Fluent UI System Icons](https://github.com/microsoft/fluentui-system-icons) (Mosaic pack) | their contributors | ISC, MIT, MIT |
| SonixOS start screen (logo mark and word) | [Sonix Player](https://github.com/Tartarus6/sonix-player) boot logo | the Sonix authors | GPL v3 |
| Fonts | Inter, Lexend, Nunito, Noto Sans, Source Sans 3, Atkinson Hyperlegible, Comfortaa, JetBrains Mono, Merriweather, Oswald, Quicksand, Space Grotesk, Doto; Open Sans (Mosaic font) | their designers | SIL OFL 1.1; Open Sans: Apache 2.0 (licence file next to each font) |

The Rockbox effects were rewritten from fixed point to floating point to fit Sonix's
audio path; the original copyright notices are kept in
[`sonix-player/src/system/audio/pbe.c`](sonix-player/src/system/audio/pbe.c).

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
