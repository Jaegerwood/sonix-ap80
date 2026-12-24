// The stopwatch on the More page. The idea and the time keeping are from the
// josephmalam/sonix-visualiser fork (GPL-3).
#include "stopwatch.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/lang.h"
#include "src/system/device/power.h"

lv_obj_t *stopwatch_screen;

// Each character has a cell of its own, so the digits stand still while they
// change: "05:23.41", and from an hour on "1:05:23".
#define CELLS 8
#define DIGIT_W 42
#define MARK_W 18
#define READOUT_H 84
#define TICK_MS 50

static lv_obj_t *readout, *cells[CELLS];
static char shown[CELLS + 1];
static lv_obj_t *toggle_btn, *toggle_label, *reset_btn, *reset_label;
static lv_timer_t *timer;
static uint64_t started_ms, kept_ms;
static bool running;

// A clock that goes on counting while the player is suspended.
static uint64_t now_ms(void) {
	struct timespec ts = {0};
	if (clock_gettime(CLOCK_BOOTTIME, &ts) != 0) {
		clock_gettime(CLOCK_MONOTONIC, &ts);
	}
	return (uint64_t)ts.tv_sec * 1000u + (uint64_t)ts.tv_nsec / 1000000u;
}

static void show_time(void) {
	uint64_t ms = kept_ms + (running ? now_ms() - started_ms : 0);
	unsigned long seconds = (unsigned long)(ms / 1000u);
	char text[32];
	if (seconds < 3600) {
		snprintf(text, sizeof(text), "%02lu:%02lu.%02u", seconds / 60, seconds % 60, (unsigned)(ms / 10u % 100u));
	} else {
		snprintf(text, sizeof(text), "%lu:%02lu:%02lu", seconds / 3600 % 100, seconds / 60 % 60, seconds % 60);
	}
	if (strcmp(text, shown) == 0) {
		return;
	}
	int len = (int)strlen(text), width = 0;
	for (int i = 0; i < len; i++) {
		width += text[i] >= '0' && text[i] <= '9' ? DIGIT_W : MARK_W;
	}
	int x = (lv_obj_get_style_width(readout, 0) - width) / 2;
	for (int i = 0; i < CELLS; i++) {
		if (i >= len) {
			lv_label_set_text(cells[i], "");
			continue;
		}
		int cell_w = text[i] >= '0' && text[i] <= '9' ? DIGIT_W : MARK_W;
		if (text[i] != shown[i]) {
			lv_label_set_text_fmt(cells[i], "%c", text[i]);
		}
		lv_obj_set_width(cells[i], cell_w);
		lv_obj_set_x(cells[i], x);
		x += cell_w;
	}
	memset(shown, 0, sizeof(shown));
	memcpy(shown, text, (size_t)(len < CELLS ? len : CELLS));
}

static void refresh(void) {
	lv_label_set_text(toggle_label, tr(running ? "stopwatch_pause" : kept_ms > 0 ? "stopwatch_resume" : "stopwatch_start"));
	lv_obj_set_state(reset_btn, LV_STATE_DISABLED, !running && kept_ms == 0);
	show_time();
	if (running && lv_screen_active() == stopwatch_screen) {
		lv_timer_resume(timer);
	} else {
		lv_timer_pause(timer);
	}
}

static void tick_cb(lv_timer_t *unused) {
	(void)unused;
	// With the screen dark there is nobody to draw for: only a look, once a
	// second, at whether it is lit again.
	bool lit = power_screen_is_on();
	lv_timer_set_period(timer, lit ? TICK_MS : 1000);
	if (lit) {
		show_time();
	}
}

static void toggle_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) {
		return;
	}
	uint64_t now = now_ms();
	if (running) {
		kept_ms += now - started_ms;
	} else {
		started_ms = now;
	}
	running = !running;
	refresh();
}

static void reset_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) {
		return;
	}
	running = false;
	kept_ms = 0;
	refresh();
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	refresh();
}

static void unloaded_cb(lv_event_t *e) {
	(void)e;
	lv_timer_pause(timer);
}

static lv_obj_t *make_button(lv_obj_t *parent, int height, lv_event_cb_t cb, lv_obj_t **label) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, lv_pct(100), height);
	lv_obj_set_style_radius(btn, 16, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_set_event_bubble(btn, true);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
	*label = lv_label_create(btn);
	lv_obj_set_style_text_font(*label, &font_ui_28, 0);
	lv_obj_center(*label);
	return btn;
}

// The colours set by hand, again after a theme or accent change.
static void refresh_theme(void) {
	const theme_palette_t *t = theme();
	lv_obj_set_style_bg_color(toggle_btn, t->accent, 0);
	lv_obj_set_style_text_color(toggle_label, lv_color_brightness(t->accent) >= 145 ? lv_color_hex(0x202124) : lv_color_white(), 0);
	lv_obj_set_style_bg_color(reset_btn, t->surface_pressed, 0);
	lv_obj_set_style_text_color(reset_label, t->text_primary, 0);
}

void stopwatch_init(gui_config_t *cfg) {
	lv_obj_add_style(stopwatch_screen, &theme_style_screen, 0);
	lv_obj_set_scrollable(stopwatch_screen, false);
	settingsrow_title(stopwatch_screen, cfg, "stopwatch");

	int top = settingsrow_content_top(cfg);
	int width = (int)cfg->screen_width - 2 * cfg->padding;
	lv_obj_t *page = lv_obj_create(stopwatch_screen);
	lv_obj_remove_style_all(page);
	lv_obj_set_pos(page, cfg->padding, top);
	lv_obj_set_size(page, width, (int)cfg->screen_height - top - cfg->padding);
	lv_obj_set_scrollable(page, false);
	lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(page, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_row(page, 14, 0);
	switcher_attach_back_gesture(page);

	readout = lv_obj_create(page);
	lv_obj_remove_style_all(readout);
	lv_obj_set_size(readout, width, READOUT_H);
	lv_obj_set_scrollable(readout, false);
	lv_obj_set_clickable(readout, false);
	lv_obj_set_style_margin_bottom(readout, 40, 0);
	for (int i = 0; i < CELLS; i++) {
		cells[i] = lv_label_create(readout);
		lv_label_set_text(cells[i], "");
		lv_label_set_long_mode(cells[i], LV_LABEL_LONG_CLIP);
		lv_obj_add_style(cells[i], &theme_style_text, 0);
		lv_obj_set_style_text_font(cells[i], &font_ui_64_bold, 0);
		lv_obj_set_style_text_align(cells[i], LV_TEXT_ALIGN_CENTER, 0);
	}

	toggle_btn = make_button(page, 104, toggle_cb, &toggle_label);
	reset_btn = make_button(page, 72, reset_cb, &reset_label);
	lv_label_set_text(reset_label, tr("reset"));
	refresh_theme();
	theme_register_refresh(refresh_theme);

	timer = lv_timer_create(tick_cb, TICK_MS, NULL);
	lv_timer_pause(timer);
	refresh();

	lv_obj_add_event_cb(stopwatch_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(stopwatch_screen, unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
}
