#include "big_screen_bridge.h"

#include <string.h>

void bridge_init(big_screen_bridge_t *b) {
    memset(b, 0, sizeof(*b));
}

uint16_t bridge_dirty_tiles(big_screen_bridge_t *b, const uint16_t *fb, uint8_t out_ids[225]) {
    uint16_t dirty = 0U;
    for (uint8_t ty = 0U; ty < 15U; ++ty) {
        for (uint8_t tx = 0U; tx < 15U; ++tx) {
            uint32_t h = 2166136261U;
            for (uint8_t y = 0U; y < 16U; ++y) {
                const uint16_t *row = &fb[(uint32_t)(ty * 16U + y) * 240U + tx * 16U];
                for (uint8_t x = 0U; x < 16U; ++x) {
                    h = (h ^ row[x]) * 16777619U;
                }
            }
            uint8_t id = (uint8_t)(ty * 15U + tx);
            if (h != b->tile_hash[id]) {
                b->tile_hash[id] = h;
                out_ids[dirty++] = id;
            }
        }
    }
    return dirty;
}
