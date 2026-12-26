#include "ui_theme.h"
#include "xy_pad.h"

void ui_fill_rect(uint16_t *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t col);

void ui_draw_kaoss(uint16_t *fb, const xy_pad_t *pad) {
    ui_fill_rect(fb, 168U, 168U, 64U, 64U, UI_COL_ARDOISE);
    uint16_t px = (uint16_t)(172U + pad->x * 52.0f);
    uint16_t py = (uint16_t)(224U - pad->y * 52.0f);
    ui_fill_rect(fb, px, py, 6U, 6U, UI_COL_OCRE);
}
