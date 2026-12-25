#include "noisepage.h"

#include <stdio.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/volume_overlay.h"
#include "src/system/audio/noise_playback.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"

lv_obj_t *noisepage_screen;

static noise_colour_t selected = NOISE_PINK;
static const char *const colour_names[] = {
	[NOISE_WHITE] = "noise_white",
	[NOISE_PINK] = "noise_pink",
	[NOISE_BROWN] = "noise_brown",
};
static lv_obj_t *colour_buttons[sizeof(colour_names) / sizeof(colour_names[0])];
static lv_obj_t *play_button;
static lv_obj_t *play_label;
static lv_obj_t *notice;
static lv_timer_t *timer;
static noise_status_t displayed_status;
static int displayed_minutes;

// On from the start: noise is mostly for falling asleep to, and left alone it
// would play the battery flat by the morning.
#define SLEEP_MINUTES_DEFAULT 60
static settingsrow_duration_t sleep_row;
static bool sleep_on;
static int sleep_minutes;

static void apply_sleep_timer(void) { noise_playback_set_timer(sleep_on ? sleep_minutes : 0); }

static void refresh(void) {
	displayed_status = noise_playback_status();
	bool active = displayed_status == NOISE_ACTIVE || displayed_status == NOISE_STOPPING;
	for (size_t i = 0; i < sizeof(colour_buttons) / sizeof(colour_buttons[0]); i++) {
		lv_obj_set_state(colour_buttons[i], LV_STATE_CHECKED, i == (size_t)selected);
		lv_obj_set_state(colour_buttons[i], LV_STATE_DISABLED, active);
	}
	lv_obj_set_state(play_button, LV_STATE_DISABLED, displayed_status == NOISE_STOPPING);
	const char *action = active ? tr("noise_stop") : tr("noise_start");
	if (displayed_status == NOISE_STOPPING) {
		action = tr("noise_stopping");
	}
	displayed_minutes = noise_playback_minutes_left();
	if (displayed_status == NOISE_ACTIVE && displayed_minutes > 0) {
		// "min" is not translated, as on the wheels below.
		char text[96];
		snprintf(text, sizeof(text), "%s · %d min", action, displayed_minutes);
		lv_label_set_text(play_label, text);
	} else {
		lv_label_set_text(play_label, action);
	}

	const char *message = "";
	if (displayed_status == NOISE_OUTPUT_BUSY) {
		message = tr("noise_output_busy");
	} else if (displayed_status == NOISE_OUTPUT_ERROR) {
		message = tr("noise_output_error");
	}
	lv_label_set_text(notice, message);
	lv_obj_set_hidden(notice, !message[0]);
}

static void poll(lv_timer_t *unused) {
	(void)unused;
	if (noise_playback_status() != displayed_status || noise_playback_minutes_left() != displayed_minutes) {
		refresh();
	}
}

static void select_colour(lv_event_t *e) {
	if (switcher_back_drag_active()) {
		return;
	}
	selected = (noise_colour_t)(intptr_t)lv_event_get_user_data(e);
	refresh();
}

static void toggle_playback(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) {
		return;
	}
	noise_status_t status = noise_playback_status();
	if (status == NOISE_ACTIVE) {
		noise_playback_stop();
	} else if (status != NOISE_STOPPING) {
		noise_playback_start(selected);
	}
	refresh();
}

static void sleep_toggle_cb(lv_event_t *e) {
	(void)e;
	sleep_on = lv_obj_has_state(sleep_row.toggle, LV_STATE_CHECKED);
	settingsrow_duration_expanded(&sleep_row, sleep_on);
	if (sleep_on) {
		// The wheels may have opened below the edge of the page.
		lv_obj_scroll_to_view(sleep_row.card, LV_ANIM_ON);
	}
	config_set_int("noise", "sleep_timer", sleep_on ? 1 : 0);
	config_save();
	apply_sleep_timer();
}

static void sleep_wheel_cb(lv_event_t *e) {
	(void)e;
	int minutes = settingsrow_duration_minutes(&sleep_row);
	if (minutes == sleep_minutes) {
		return;
	}
	sleep_minutes = minutes;
	config_set_int("noise", "sleep_minutes", minutes);
	config_save();
	apply_sleep_timer();
}

static void loaded(lv_event_t *e) {
	(void)e;
	settingsrow_duration_repaint(&sleep_row);
	volume_overlay_allow_outside_player(true);
	refresh();
	lv_timer_resume(timer);
}

static void leaving(lv_event_t *e) {
	(void)e;
	noise_playback_stop();
	lv_timer_pause(timer);
	volume_overlay_allow_outside_player(false);
}

bool noisepage_key(gui_key_t key) {
	noise_status_t status = noise_playback_status();
	if (status != NOISE_ACTIVE && status != NOISE_STOPPING) {
		return false;
	}
	if (key == GUI_KEY_PLAY_PAUSE) {
		noise_playback_stop();
	}
	return true;
}

static lv_obj_t *make_button(lv_obj_t *parent, const char *text, lv_obj_t **label) {
	lv_obj_t *button = lv_btn_create(parent);
	lv_obj_set_size(button, lv_pct(100), 66);
	lv_obj_add_style(button, &theme_style_card, 0);
	lv_obj_add_style(button, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_radius(button, 12, 0);
	lv_obj_set_style_shadow_width(button, 0, 0);
	lv_obj_set_event_bubble(button, true);
	*label = lv_label_create(button);
	lv_obj_add_style(*label, &theme_style_text, 0);
	lv_obj_set_style_text_font(*label, &font_ui_24, 0);
	lv_obj_center(*label);
	lv_label_set_text(*label, tr(text));
	return button;
}

void noisepage_init(gui_config_t *cfg) {
	lv_obj_add_style(noisepage_screen, &theme_style_screen, 0);
	lv_obj_set_scrollable(noisepage_screen, false);
	settingsrow_title(noisepage_screen, cfg, "noise_generator");

	int top = settingsrow_content_top(cfg);
	lv_obj_t *page = lv_obj_create(noisepage_screen);
	lv_obj_remove_style_all(page);
	lv_obj_set_pos(page, cfg->padding, top);
	lv_obj_set_size(page, cfg->screen_width - 2 * cfg->padding, cfg->screen_height - top - cfg->padding);
	lv_obj_set_scroll_dir(page, LV_DIR_VER);
	lv_obj_set_style_pad_row(page, 14, 0);
	lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	switcher_attach_back_gesture(page);

	for (size_t i = 0; i < sizeof(colour_names) / sizeof(colour_names[0]); i++) {
		lv_obj_t *label;
		lv_obj_t *button = make_button(page, colour_names[i], &label);
		lv_obj_add_style(button, &theme_style_accent_bg, LV_STATE_CHECKED);
		// On a checked button, let the parent set the contrasting label colour.
		lv_obj_remove_style(label, &theme_style_text, 0);
		lv_obj_add_style(button, &theme_style_text, 0);
		lv_obj_set_style_text_color(button, lv_color_white(), LV_STATE_CHECKED);
		lv_obj_add_event_cb(button, select_colour, LV_EVENT_CLICKED, (void *)(intptr_t)i);
		colour_buttons[i] = button;
	}
	play_button = make_button(page, "noise_start", &play_label);
	lv_obj_set_style_margin_top(play_button, 12, 0);
	lv_obj_add_event_cb(play_button, toggle_playback, LV_EVENT_CLICKED, NULL);

	notice = lv_label_create(page);
	lv_obj_set_width(notice, lv_pct(100));
	lv_obj_add_style(notice, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(notice, &font_ui_20, 0);
	lv_obj_set_style_text_align(notice, LV_TEXT_ALIGN_CENTER, 0);
	lv_label_set_long_mode(notice, LV_LABEL_LONG_WRAP);

	sleep_on = config_get_int("noise", "sleep_timer", 1) != 0;
	sleep_minutes = (int)config_get_int("noise", "sleep_minutes", SLEEP_MINUTES_DEFAULT);
	if (sleep_minutes < 0 || sleep_minutes > 23 * 60 + 59) {
		sleep_minutes = SLEEP_MINUTES_DEFAULT;
	}
	settingsrow_toggle_duration(page, "sleep_timer", sleep_toggle_cb, sleep_wheel_cb, &sleep_row);
	settingsrow_duration_set_minutes(&sleep_row, sleep_minutes);
	settingsrow_duration_expanded(&sleep_row, sleep_on);
	apply_sleep_timer();

	lv_obj_add_event_cb(noisepage_screen, loaded, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(noisepage_screen, leaving, LV_EVENT_SCREEN_UNLOAD_START, NULL);
	timer = lv_timer_create(poll, 100, NULL);
	lv_timer_pause(timer);
	refresh();
}
