#ifndef STOPWATCH_H
#define STOPWATCH_H

#include "src/gui/shell/gui.h"

// More > Stopwatch. It goes on counting when the page is left and while the
// player sleeps; switching the player off forgets it.
extern lv_obj_t *stopwatch_screen;
void stopwatch_init(gui_config_t *cfg);

#endif
