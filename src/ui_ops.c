#include "ui_theme.h"

void ui_fill_rect(uint16_t *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t col) {
    for (uint16_t dy = 0; dy < h && (y + dy) < UI_H; ++dy) {
        for (uint16_t dx = 0; dx < w && (x + dx) < UI_W; ++dx) {
            fb[(uint32_t)(y + dy) * UI_W + (x + dx)] = col;
        }
    }
}
