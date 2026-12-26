#ifndef T8_GLUE_H
#define T8_GLUE_H

#include <stdint.h>

typedef struct {
    float sidechain_depth; /* 0..1 */
    uint8_t step_loop_len; /* 0 = off, 1, 2 ou 4 pas */
    uint8_t loop_anchor;
} t8_glue_t;

void t8_glue_init(t8_glue_t *g);
float t8_glue_duck_gain(const t8_glue_t *g, float kick_env);
uint8_t t8_glue_map_step(const t8_glue_t *g, uint8_t step);

#endif /* T8_GLUE_H */
