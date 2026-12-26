#ifndef XY_PAD_H
#define XY_PAD_H

#include <stdint.h>

typedef struct {
    uint8_t cc_x;
    uint8_t cc_y;
    float x;
    float y;
} xy_pad_t;

void xy_pad_init(xy_pad_t *p);
uint8_t xy_pad_on_cc(xy_pad_t *p, uint8_t cc, uint8_t val);

#endif /* XY_PAD_H */
