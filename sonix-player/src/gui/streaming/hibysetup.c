#include "hibysetup.h"

#ifdef SONIX_INTERNAL

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/confirm.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/powermenu.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/theme.h"
#include "src/system/net/wifi.h"
#include "src/system/streaming/hibyfw.h"
#include "src/system/streaming/hibykeys.h"

// Which card file was tried last ("name size mtime"), so a file that gave
// nothing is not read again at every start.
#define TRIED_PATH "/usr/data/sonix/hiby_player.tried"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static bool busy;
static volatile bool cancel_flag;

// The value label of the button row, while it exists (cleared when the page
// is rebuilt and the row deleted).
static lv_obj_t *status_label;
static int last_pct = -1;

static void restart_cb(void *user) {
	(void)user;
	powermenu_reboot();
}

static void offer_restart_cb(void *user) {
	(void)user;
	if (status_label) {
		lv_label_set_text(status_label, "Done");
	}
	confirm_show("Qobuz and Tidal are ready", "Sonix needs to restart once to use them.", "Restart", restart_cb,
				 NULL);
}

static void set_status_cb(void *user) {
	char *text = user;
	if (status_label) {
		lv_label_set_text(status_label, text);
	}
	free(text);
}

static void post_status(const char *text) {
	char *copy = strdup(text);
	if (copy && !gui_post(set_status_cb, copy)) {
		free(copy);
	}
}

static void progress_cb(long done, long total, void *user) {
	(void)user;
	int pct = total > 0 ? (int)(done * 100 / total) : 0;
	if (pct != last_pct) {
		last_pct = pct;
		char text[16];
		snprintf(text, sizeof(text), "%d%%", pct);
		post_status(text);
	}
}

static bool start_job(void) {
	pthread_mutex_lock(&lock);
	bool ok = !busy;
	busy = true;
	pthread_mutex_unlock(&lock);
	return ok;
}

static void end_job(void) {
	pthread_mutex_lock(&lock);
	busy = false;
	pthread_mutex_unlock(&lock);
}

static void *download_thread(void *arg) {
	(void)arg;
	char err[160];
	last_pct = -1;
	mkdir("/usr/data/sonix", 0755);
	post_status("Connecting...");
	bool ok = hibyfw_extract_url(HIBYFW_URL, HIBY_PLAYER_COPY, err, sizeof(err), &cancel_flag, progress_cb, NULL);
	if (ok) {
		printf("hibysetup: HiBy's player taken from Hidizs's firmware download\n");
		gui_post(offer_restart_cb, NULL);
	} else {
		printf("hibysetup: download failed: %s\n", err);
		post_status("Failed");
		char msg[200];
		snprintf(msg, sizeof(msg), "Setup failed: %s", err);
		gui_notify_popup(msg);
	}
	end_job();
	return NULL;
}

static void setup_clicked_cb(lv_event_t *e) {
	(void)e;
	wifi_status_t st;
	wifi_get_status(&st);
	if (st.state != WIFI_STATE_CONNECTED || !st.ip[0]) {
		gui_notify_popup("Connect to Wi-Fi first");
		return;
	}
	if (!start_job()) {
		return; // already running
	}
	cancel_flag = false;
	pthread_t t;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	pthread_attr_setstacksize(&attr, 256 * 1024);
	if (pthread_create(&t, &attr, download_thread, NULL) != 0) {
		end_job();
		gui_notify_popup("Setup failed: could not start");
	}
	pthread_attr_destroy(&attr);
}

static void status_deleted_cb(lv_event_t *e) {
	if (lv_event_get_target(e) == status_label) {
		status_label = NULL;
	}
}

void hibysetup_add_row(lv_obj_t *container) {
	lv_obj_t *note = lv_label_create(container);
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, &font_ui_20, 0);
	lv_label_set_text(note, "Qobuz and Tidal need a file from Hidizs's own firmware for this player. Sonix can "
							"fetch it over Wi-Fi (a few MB), then restarts once.");
	lv_obj_t *value = NULL;
	lv_obj_t *row = settingsrow_add(container, "Set up Qobuz & Tidal", &value, setup_clicked_cb, NULL);
	lv_obj_set_style_margin_top(row, 12, 0);
	status_label = value;
	if (status_label) {
		pthread_mutex_lock(&lock);
		bool running = busy;
		pthread_mutex_unlock(&lock);
		lv_label_set_text(status_label, running ? "Working..." : "");
		lv_obj_add_event_cb(status_label, status_deleted_cb, LV_EVENT_DELETE, NULL);
	}
}

void hibysetup_card_check(const char *card_root) {
	if (!card_root || !card_root[0]) {
		return;
	}
	struct stat have;
	bool have_copy = stat(HIBY_PLAYER_COPY, &have) == 0 && have.st_size > 0;
	char tried[256] = "";
	FILE *f = fopen(TRIED_PATH, "r");
	if (f) {
		if (!fgets(tried, sizeof(tried), f)) {
			tried[0] = '\0';
		}
		fclose(f);
		tried[strcspn(tried, "\n")] = '\0';
	}
	static const char *const NAMES[] = {HIBYFW_CARD_NAME, HIBYFW_CARD_NAME_STOCK};
	for (size_t i = 0; i < sizeof(NAMES) / sizeof(NAMES[0]); i++) {
		// The stock name is also where Sonix's own updates are put: only worth
		// a look while nothing is set up.
		if (i == 1 && have_copy) {
			continue;
		}
		char path[512];
		snprintf(path, sizeof(path), "%s/%s", card_root, NAMES[i]);
		struct stat st;
		if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)) {
			continue;
		}
		char sig[256];
		snprintf(sig, sizeof(sig), "%s %lld %lld", NAMES[i], (long long)st.st_size, (long long)st.st_mtime);
		if (strcmp(sig, tried) == 0) {
			continue;
		}
		if (!start_job()) {
			return;
		}
		mkdir("/usr/data/sonix", 0755);
		f = fopen(TRIED_PATH, "w");
		if (f) {
			fprintf(f, "%s\n", sig);
			fclose(f);
		}
		char err[160];
		gui_notify_popup("Setting up Qobuz and Tidal from the card...");
		bool ok = hibyfw_extract_file(path, HIBY_PLAYER_COPY, err, sizeof(err), NULL, NULL);
		end_job();
		if (ok) {
			printf("hibysetup: HiBy's player taken from %s\n", path);
			gui_post(offer_restart_cb, NULL);
			return;
		}
		printf("hibysetup: %s: %s\n", path, err);
		if (i == 0) { // the file put there for this: say why it did not work
			char msg[200];
			snprintf(msg, sizeof(msg), "%s: %s", HIBYFW_CARD_NAME, err);
			gui_notify_popup(msg);
		}
	}
}

#else // !SONIX_INTERNAL

void hibysetup_add_row(lv_obj_t *container) { (void)container; }
void hibysetup_card_check(const char *card_root) { (void)card_root; }

#endif
