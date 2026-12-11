#ifndef RESPATH_H
#define RESPATH_H

// Root of the resource tree. Absolute on the device, relative to the working
// directory on the host.
#ifdef HOST_BUILD
#define RESOURCE_DIR "usr/resource"
#else
#define RESOURCE_DIR "/usr/resource"
#endif

// Every device build of this tree is for the AP80 Pro Max, whether it runs
// from the card or is flashed in place of HiBy OS. Code that differs because
// of the AP80's hardware (not because of where Sonix runs from) tests this.
#ifndef HOST_BUILD
#define SONIX_AP80 1
#endif

// SONIX_INTERNAL (make target INTERNAL=1): Sonix is flashed into the rootfs in
// place of HiBy OS, like the R1 build. Its resources are in /usr/resource/sonix;
// without it they are on the card.
#if !defined(HOST_BUILD) && !defined(SONIX_INTERNAL) && !defined(SONIX_SD_RESOURCE_DIR)
#define SONIX_SD_RESOURCE_DIR "/data/mnt/sd_0/sonix/resource"
#endif
#ifdef SONIX_SD_RESOURCE_DIR
// AP80 Pro Max SD build: runs from the card, the rootfs stays stock.
#define SONIX_RESOURCE_DIR SONIX_SD_RESOURCE_DIR
#else
#define SONIX_RESOURCE_DIR RESOURCE_DIR "/sonix"
#endif

// Where the optional extras live: the icon packs (icons/) and the extra fonts
// (fonts/custom/). In the internal build they do not fit in the 45 MiB rootfs
// partition, so they go on the userdata partition, copied there from the card
// by extras.c. Everywhere else they sit with the rest of the resources.
#ifdef SONIX_INTERNAL
#define SONIX_EXTRAS_DIR "/usr/data/sonix/extras"
#else
#define SONIX_EXTRAS_DIR SONIX_RESOURCE_DIR
#endif

#endif /* RESPATH_H */
