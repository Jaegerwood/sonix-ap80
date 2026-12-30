#include "noise_playback.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "src/system/audio/audio.h"
#include "src/system/audio/swvolume.h"
#include "src/system/audio/usbdac.h"
#include "src/system/bluetooth/btreceiver.h"
#include "src/system/core/utils.h"
#include "src/system/net/wifitransfer.h"
#include "src/system/remote/airplay.h"
#include "src/system/streaming/radio.h"

// The metronome's sizes, which this output is known to take. A longer buffer
// written in bigger pieces (300 ms and 40 ms) would wake the thread less, but
// since a yielding source writes without blocking it ended in an output error
// on the AP80 Pro Max.
#define CHUNK_MS 10
#define CHUNK (NOISE_PCM_RATE * CHUNK_MS / 1000)
#define BUFFER_MS 46
// An output that takes nothing: headphones changing over refuse a write or
// two. After STALL_WRITES of them in a row it is closed and opened again, and
// after OPEN_TRIES openings without a sound it is an error to show.
#define STALL_WRITES 10
#define RETRY_MS 20
#define OPEN_TRIES 4
#define REOPEN_MS 200
// How long the sleep timer takes to bring the sound down before it stops.
#define FADE_MS 30000

static atomic_int status = NOISE_IDLE;
// The GUI thread alone starts and joins the worker. The chosen colour is fixed
// until that worker exits; status is the only state shared while it runs.
static pthread_t worker;
static bool joinable;
static noise_colour_t selected_colour;

// The sleep timer counts in the worker, which is awake anyway: the GUI's own
// timers are slowed or stopped with the screen dark.
static atomic_int timer_minutes;
static atomic_bool timer_restart;
static atomic_int minutes_left;

static uint64_t now_us(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}

static bool output_busy(void) {
	if (audio_get_status() == AUDIO_STATUS_PLAYING || radio_is_playing() || radio_is_connecting() || btreceiver_is_streaming() || usbdac_is_active()) {
		return true;
	}
	if (airplay_running()) {
		airplay_state_t airplay;
		airplay_get_state(&airplay);
		return airplay.playing;
	}
	return false;
}

static void finish(noise_status_t result) {
	// A stop requested during an open or failed write isn't an error to show.
	int expected = NOISE_ACTIVE;
	if (!atomic_compare_exchange_strong(&status, &expected, result)) {
		atomic_store(&status, NOISE_IDLE);
	}
}

// Brings the last FADE_MS down to nothing. `left_us` is what the timer has left.
static void fade_out(int16_t *pcm, uint64_t left_us) {
	if (left_us >= FADE_MS * 1000u) {
		return;
	}
	int32_t gain = (int32_t)(left_us / 1000u * 32768u / FADE_MS);
	for (int i = 0; i < CHUNK * 2; i++) {
		pcm[i] = (int16_t)(pcm[i] * gain / 32768);
	}
}

static bool still_wanted(void) { return noise_playback_status() == NOISE_ACTIVE && !audio_external_wanted(); }

// `*openings` counts the tries since the output last took anything.
static bool open_output(int *openings) {
	while (*openings < OPEN_TRIES && noise_playback_status() == NOISE_ACTIVE) {
		if ((*openings)++ > 0) {
			usleep(REOPEN_MS * 1000);
		}
		if (output_busy()) {
			break; // something started meanwhile: it has the output
		}
		if (audio_external_begin_yielding(NOISE_PCM_RATE, 2, 16, BUFFER_MS)) {
			return true;
		}
		fprintf(stderr, "noise: could not open audio output (try %d)\n", *openings);
	}
	return false;
}

static void *play_noise(void *unused) {
	(void)unused;
	if (output_busy()) {
		finish(NOISE_OUTPUT_BUSY);
		return NULL;
	}
	if (noise_playback_status() != NOISE_ACTIVE) {
		finish(NOISE_IDLE);
		return NULL;
	}
	int openings = 0;
	if (!open_output(&openings)) {
		finish(output_busy() ? NOISE_OUTPUT_BUSY : NOISE_OUTPUT_ERROR);
		return NULL;
	}
	thread_be_realtime("noise", 10);

	noise_pcm_t noise;
	int16_t pcm[CHUNK * 2];
	uint64_t deadline = now_us();
	noise_pcm_init(&noise, selected_colour, (uint32_t)deadline);
	noise_status_t result = NOISE_IDLE;
	int stalled = 0;
	uint64_t sleep_at = 0; // 0: no timer
	atomic_store(&timer_restart, true);
	while (still_wanted()) {
		if (atomic_exchange(&timer_restart, false)) {
			int minutes = atomic_load(&timer_minutes);
			sleep_at = minutes > 0 ? now_us() + (uint64_t)minutes * 60000000u : 0;
			atomic_store(&minutes_left, minutes);
		}
		noise_pcm_render(&noise, pcm, CHUNK);
		if (sleep_at) {
			uint64_t now = now_us();
			if (now >= sleep_at) {
				fprintf(stderr, "noise: the sleep timer has run out; stopping\n");
				break;
			}
			atomic_store(&minutes_left, (int)((sleep_at - now + 59999999u) / 60000000u));
			fade_out(pcm, sleep_at - now);
		}
		swvolume_apply_s16(pcm, CHUNK * 2);
		uint64_t before = now_us();
		int written = audio_external_write(pcm, CHUNK);
		if (written != CHUNK) {
			if (!still_wanted()) {
				break;
			}
			if (++stalled >= STALL_WRITES) {
				fprintf(stderr, "noise: the output takes nothing (%d of %d frames); opening it again\n", written, CHUNK);
				audio_external_end();
				if (openings == 0) {
					openings = 1; // wait before opening: whoever asked for the output gets it first
				}
				if (!open_output(&openings)) {
					result = output_busy() ? NOISE_IDLE : NOISE_OUTPUT_ERROR;
					break;
				}
				stalled = 0;
			} else {
				usleep(RETRY_MS * 1000);
			}
			deadline = now_us() + BUFFER_MS * 1000u;
			continue;
		}
		stalled = 0;
		openings = 0;
		// ALSA normally paces the generator. Cap the lead if it doesn't
		// (for example, when running with an ALSA null output).
		uint64_t after = now_us();
		deadline += CHUNK_MS * 1000u;
		uint64_t limit = after + BUFFER_MS * 1000u;
		if (after - before >= 1000) {
			deadline = limit;
		} else if (deadline > limit) {
			usleep((useconds_t)(deadline - limit));
		}
	}
	audio_external_end();
	atomic_store(&minutes_left, 0);
	finish(result);
	return NULL;
}

void noise_playback_start(noise_colour_t colour) {
	noise_status_t current = noise_playback_status();
	if (current == NOISE_ACTIVE || current == NOISE_STOPPING) {
		return;
	}
	if (joinable) {
		pthread_join(worker, NULL);
		joinable = false;
	}
	if (wifitransfer_running()) {
		atomic_store(&status, NOISE_OUTPUT_BUSY);
		return;
	}
	selected_colour = colour;
	atomic_store(&status, NOISE_ACTIVE);
	int err = pthread_create(&worker, NULL, play_noise, NULL);
	if (err != 0) {
		fprintf(stderr, "noise: could not start playback thread (%d)\n", err);
		atomic_store(&status, NOISE_OUTPUT_ERROR);
		return;
	}
	joinable = true;
}

void noise_playback_stop(void) {
	int expected = NOISE_ACTIVE;
	atomic_compare_exchange_strong(&status, &expected, NOISE_STOPPING);
}

noise_status_t noise_playback_status(void) { return atomic_load(&status); }

void noise_playback_set_timer(int minutes) {
	atomic_store(&timer_minutes, minutes > 0 ? minutes : 0);
	atomic_store(&timer_restart, true);
}

int noise_playback_minutes_left(void) { return atomic_load(&minutes_left); }

void noise_playback_note_activity(void) { atomic_store(&timer_restart, true); }
