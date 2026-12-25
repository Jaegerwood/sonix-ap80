#ifndef NOISE_PLAYBACK_H
#define NOISE_PLAYBACK_H

#include "noise_pcm.h"

typedef enum {
	NOISE_IDLE,
	NOISE_ACTIVE,
	NOISE_STOPPING,
	NOISE_OUTPUT_BUSY,
	NOISE_OUTPUT_ERROR,
} noise_status_t;

// Called on the GUI thread. Start and stop do not wait for the PCM.
void noise_playback_start(noise_colour_t colour);
void noise_playback_stop(void);
noise_status_t noise_playback_status(void);

// Stops by itself this many minutes after starting, fading out first; 0 plays
// on until stopped. Set while playing, it counts from now.
void noise_playback_set_timer(int minutes);

// Whole minutes left, rounded up, or 0 when no timer is counting.
int noise_playback_minutes_left(void);

// A button press means the listener is still awake: the stretch starts again,
// as the music's sleep timer does. From any thread.
void noise_playback_note_activity(void);

#endif
