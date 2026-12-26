#include "song_mode.h"
#include <string.h>

void song_mode_init(song_mode_t *s) {
    memset(s, 0, sizeof(*s));
    s->count = 1U;
}
