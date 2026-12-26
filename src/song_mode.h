#ifndef SONG_MODE_H
#define SONG_MODE_H

#include <stdint.h>

typedef struct {
    uint8_t pattern_idx;
    uint8_t repeats;
} song_scene_t;

typedef struct {
    song_scene_t scenes[32];
    uint8_t count;
    uint8_t cur;
} song_mode_t;

void song_mode_init(song_mode_t *s);

#endif /* SONG_MODE_H */
