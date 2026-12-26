#include "ui_theme.h"
#include "ui_menu.h"

void ui_fill_rect(uint16_t *fb, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t col);

void ui_draw_header(uint16_t *fb, uint8_t active_tab) {
    ui_fill_rect(fb, 0U, 0U, UI_W, 28U, UI_COL_ARDOISE);
    for (uint8_t t = 0U; t < 6U; ++t) {
        uint16_t bg = (t == active_tab) ? UI_COL_OCRE : UI_COL_SAUGE;
        (void)ui_menu_label(t);
        ui_fill_rect(fb, (uint16_t)(t * 40U + 2U), 4U, 36U, 20U, bg);
    }
}
