#ifndef UI_ZOOM_H
#define UI_ZOOM_H

#include <stdint.h>

typedef struct {
    uint32_t until_ms;
    uint8_t param_id;
    uint8_t value;
} ui_zoom_t;

void ui_zoom_trigger(ui_zoom_t *z, uint32_t now_ms, uint8_t param_id, uint8_t value);
uint8_t ui_zoom_active(const ui_zoom_t *z, uint32_t now_ms);

#endif /* UI_ZOOM_H */
