#include "ui_zoom.h"

void ui_zoom_trigger(ui_zoom_t *z, uint32_t now_ms, uint8_t param_id, uint8_t value) {
    z->until_ms = now_ms + 1200U; /* Zoom 1,2 s */
    z->param_id = param_id;
    z->value = value;
}

uint8_t ui_zoom_active(const ui_zoom_t *z, uint32_t now_ms) {
    return (now_ms < z->until_ms) ? 1U : 0U;
}
