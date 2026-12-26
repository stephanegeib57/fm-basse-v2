#ifndef BIG_SCREEN_BRIDGE_H
#define BIG_SCREEN_BRIDGE_H

#include <stdint.h>

typedef struct {
    uint32_t tile_hash[225];
} big_screen_bridge_t; /* grille 15x15 de tuiles 16x16 px */

void bridge_init(big_screen_bridge_t *b);
uint16_t bridge_dirty_tiles(big_screen_bridge_t *b, const uint16_t *fb, uint8_t out_ids[225]);

#endif /* BIG_SCREEN_BRIDGE_H */
