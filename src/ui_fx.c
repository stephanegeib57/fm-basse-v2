#include "ui_theme.h"

void ui_fill_rect(uint16_t *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t col);

void ui_draw_fx_bars(uint16_t *fb, uint8_t comp, uint8_t mod, uint8_t dly, uint8_t rev) {
    const uint8_t vals[4] = { comp, mod, dly, rev };
    for (uint8_t i = 0U; i < 4U; ++i) {
        ui_fill_rect(fb, (uint16_t)(16U + i * 54U), 120U, 36U, (uint16_t)(vals[i] >> 1), UI_COL_SABLE);
    }
}
