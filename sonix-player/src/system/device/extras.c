#define _GNU_SOURCE // nftw
#include "src/system/device/extras.h"

#include "src/system/core/respath.h"

#if defined(SONIX_INTERNAL) && !defined(HOST_BUILD)

#include <dirent.h>
#include <errno.h>
#include <ftw.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include "src/gui/shell/gui.h"
#include "src/gui/streaming/hibysetup.h"
#include "src/system/core/utils.h"
#include "src/system/device/system.h"
#include "src/system/streaming/streamkeys.h"

#define CARD_FOLDER "sonix-extras"
#define VERSION_NAME "VERSION"
// SONIX_EXTRAS_DIR is "<parent>/extras"; the new copy is built beside it and
// swapped in by rename(), so the interface never reads a half-copied folder.
#define EXTRAS_PARENT "/usr/data/sonix"
#define EXTRAS_NEW EXTRAS_PARENT "/extras.new"
#define EXTRAS_OLD EXTRAS_PARENT "/extras.old"

// How long to wait for the card after start-up, in steps of WAIT_STEP_S.
#define WAIT_TOTAL_S 300
#define WAIT_STEP_S 3
// Room left free on userdata after the copy: the settings, the reader's file
// and the streaming sessions live there too.
#define SPARE_BYTES (4LL * 1024 * 1024)
// No sane extras file is bigger; a larger one is a mistake on the card.
#define FILE_MAX_BYTES (16LL * 1024 * 1024)

static long long tree_bytes;
static int tree_files;

static int sum_entry(const char *path, const struct stat *st, int type, struct FTW *ftw) {
	(void)path;
	(void)ftw;
	if (type == FTW_F && S_ISREG(st->st_mode)) {
		tree_bytes += st->st_size;
		tree_files++;
	}
	return 0;
}

static int remove_entry(const char *path, const struct stat *st, int type, struct FTW *ftw) {
	(void)st;
	(void)ftw;
	if (type == FTW_DP) {
		rmdir(path);
	} else {
		unlink(path);
	}
	return 0;
}

static void remove_tree(const char *path) {
	struct stat st;
	if (lstat(path, &st) != 0) {
		return;
	}
	// FTW_MOUNT: never into another filesystem, whatever is mounted below.
	nftw(path, remove_entry, 16, FTW_DEPTH | FTW_PHYS | FTW_MOUNT);
}

// The first line of `path`, trimmed. False when the file is missing or empty.
static bool read_version(const char *path, char *out, size_t size) {
	out[0] = '\0';
	FILE *f = fopen(path, "r");
	if (!f) {
		return false;
	}
	if (!fgets(out, (int)size, f)) {
		out[0] = '\0';
	}
	fclose(f);
	size_t n = strlen(out);
	while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r' || out[n - 1] == ' ' || out[n - 1] == '\t')) {
		out[--n] = '\0';
	}
	return n > 0;
}

static bool copy_file(const char *from, const char *to, off_t size) {
	if (size > FILE_MAX_BYTES) {
		printf("extras: %s is %lld bytes, skipped\n", from, (long long)size);
		return true;
	}
	FILE *in = fopen(from, "rb");
	if (!in) {
		printf("extras: cannot read %s: %s\n", from, strerror(errno));
		return false;
	}
	FILE *out = fopen(to, "wb");
	if (!out) {
		printf("extras: cannot write %s: %s\n", to, strerror(errno));
		fclose(in);
		return false;
	}
	static char buf[64 * 1024];
	bool ok = true;
	size_t got;
	while ((got = fread(buf, 1, sizeof(buf), in)) > 0) {
		if (fwrite(buf, 1, got, out) != got) {
			ok = false;
			break;
		}
	}
	if (ferror(in)) {
		ok = false;
	}
	fclose(in);
	if (fclose(out) != 0) {
		ok = false;
	}
	if (!ok) {
		printf("extras: copying %s failed\n", from);
	}
	return ok;
}

// Copies the folders and regular files under `from` into `to` (which exists).
// Hidden names (macOS's ._ files, .DS_Store) are left out, and so is VERSION
// at the top: it is written last, so a copy cut short is never taken for a
// complete one.
static bool copy_tree(const char *from, const char *to, int depth) {
	if (depth > 8) {
		return true;
	}
	DIR *d = opendir(from);
	if (!d) {
		printf("extras: cannot open %s: %s\n", from, strerror(errno));
		return false;
	}
	bool ok = true;
	struct dirent *e;
	while (ok && (e = readdir(d)) != NULL) {
		if (e->d_name[0] == '.' || (depth == 0 && strcmp(e->d_name, VERSION_NAME) == 0)) {
			continue;
		}
		char src[1024], dst[1024];
		snprintf(src, sizeof(src), "%s/%s", from, e->d_name);
		snprintf(dst, sizeof(dst), "%s/%s", to, e->d_name);
		struct stat st;
		if (stat(src, &st) != 0) {
			continue;
		}
		if (S_ISDIR(st.st_mode)) {
			if (mkdir(dst, 0755) != 0 && errno != EEXIST) {
				printf("extras: cannot create %s: %s\n", dst, strerror(errno));
				ok = false;
			} else {
				ok = copy_tree(src, dst, depth + 1);
			}
		} else if (S_ISREG(st.st_mode)) {
			ok = copy_file(src, dst, st.st_size);
		}
	}
	closedir(d);
	return ok;
}

static long long free_bytes(const char *path) {
	struct statvfs vfs;
	if (statvfs(path, &vfs) != 0) {
		return -1;
	}
	return (long long)vfs.f_bavail * (long long)vfs.f_frsize;
}

static void install(const char *card_root) {
	char card_dir[600], card_version[128], have_version[128], path[700];
	snprintf(card_dir, sizeof(card_dir), "%s/%s", card_root, CARD_FOLDER);
	snprintf(path, sizeof(path), "%s/%s", card_dir, VERSION_NAME);
	if (!read_version(path, card_version, sizeof(card_version))) {
		printf("extras: no %s/%s on the card\n", CARD_FOLDER, VERSION_NAME);
		return;
	}
	if (read_version(SONIX_EXTRAS_DIR "/" VERSION_NAME, have_version, sizeof(have_version)) &&
		strcmp(have_version, card_version) == 0) {
		printf("extras: version %s already installed\n", have_version);
		return;
	}
	printf("extras: installing version %s from the card (installed: %s)\n", card_version,
		   have_version[0] ? have_version : "none");

	tree_bytes = 0;
	tree_files = 0;
	nftw(card_dir, sum_entry, 16, FTW_PHYS);

	mkdir(EXTRAS_PARENT, 0755);
	remove_tree(EXTRAS_NEW);
	remove_tree(EXTRAS_OLD);

	// The installed copy goes first when both do not fit: it can always be
	// copied again from the card, which is right here.
	long long room = free_bytes(EXTRAS_PARENT);
	if (room >= 0 && room < tree_bytes + SPARE_BYTES) {
		printf("extras: %lld bytes free, %lld needed: removing the installed copy first\n", room, tree_bytes);
		remove_tree(SONIX_EXTRAS_DIR);
		sync();
		room = free_bytes(EXTRAS_PARENT);
	}
	if (room >= 0 && room < tree_bytes + SPARE_BYTES) {
		printf("extras: not enough room: %lld bytes free, %lld needed\n", room, tree_bytes + SPARE_BYTES);
		gui_notify_popup("Not enough internal storage for the Sonix extras");
		return;
	}

	gui_notify_popup("Installing Sonix extras from the card...");
	bool ok = mkdir(EXTRAS_NEW, 0755) == 0 && copy_tree(card_dir, EXTRAS_NEW, 0);
	if (ok) {
		snprintf(path, sizeof(path), "%s/%s", card_dir, VERSION_NAME);
		ok = copy_file(path, EXTRAS_NEW "/" VERSION_NAME, 0);
	}
	if (!ok) {
		remove_tree(EXTRAS_NEW);
		sync();
		gui_notify_popup("Installing the Sonix extras failed");
		return;
	}
	sync();

	// The swap: two renames on one filesystem.
	struct stat st;
	if (stat(SONIX_EXTRAS_DIR, &st) == 0 && rename(SONIX_EXTRAS_DIR, EXTRAS_OLD) != 0) {
		printf("extras: cannot move the old copy aside: %s\n", strerror(errno));
		remove_tree(EXTRAS_NEW);
		gui_notify_popup("Installing the Sonix extras failed");
		return;
	}
	if (rename(EXTRAS_NEW, SONIX_EXTRAS_DIR) != 0) {
		printf("extras: cannot put the new copy in place: %s\n", strerror(errno));
		rename(EXTRAS_OLD, SONIX_EXTRAS_DIR);
		remove_tree(EXTRAS_NEW);
		gui_notify_popup("Installing the Sonix extras failed");
		return;
	}
	remove_tree(EXTRAS_OLD);
	sync();
	printf("extras: version %s installed, %d files, %lld bytes\n", card_version, tree_files, tree_bytes);
	gui_notify_popup("Sonix extras installed");
}

static void *worker(void *unused) {
	(void)unused;
	thread_be_background("extras");
	for (int waited = 0; waited < WAIT_TOTAL_S; waited += WAIT_STEP_S) {
		if (storage_sd_ready()) {
			const char *root = storage_sd_root();
			if (root && root[0]) {
				// The keys were read at startup; a copy made only now (the card
				// was mounted after that) is used from the next start on.
				if (streamkeys_import_from_card(root)) {
					gui_notify_popup("Streaming keys copied from the card. Restart to use them");
				}
				// Hidizs's firmware on the card: HiBy's player out of it, for
				// the Qobuz and Tidal keys.
				hibysetup_card_check(root);
				install(root);
			}
			return NULL;
		}
		sleep(WAIT_STEP_S);
	}
	printf("extras: no card within %d s, nothing to install\n", WAIT_TOTAL_S);
	return NULL;
}

void extras_start(void) {
	pthread_t thread;
	if (pthread_create(&thread, NULL, worker, NULL) == 0) {
		pthread_detach(thread);
	} else {
		printf("extras: cannot start the worker\n");
	}
}

#else

void extras_start(void) {}

#endif
