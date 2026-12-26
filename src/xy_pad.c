#include "xy_pad.h"

void xy_pad_init(xy_pad_t *p) {
    p->cc_x = 12U;
    p->cc_y = 13U;
    p->x = 0.5f;
    p->y = 0.5f;
}

uint8_t xy_pad_on_cc(xy_pad_t *p, uint8_t cc, uint8_t val) {
    if (cc == p->cc_x) {
        p->x = (float)(val & 127U) * (1.0f / 127.0f);
        return 1U;
    }
    if (cc == p->cc_y) {
        p->y = (float)(val & 127U) * (1.0f / 127.0f);
        return 1U;
    }
    return 0U;
}
