#include "t8_glue.h"

void t8_glue_init(t8_glue_t *g) {
    g->sidechain_depth = 0.48f;
    g->step_loop_len = 0U;
    g->loop_anchor = 0U;
}

float t8_glue_duck_gain(const t8_glue_t *g, float kick_env) {
    float duck = 1.0f - g->sidechain_depth * kick_env;
    return (duck < 0.15f) ? 0.15f : duck;
}

uint8_t t8_glue_map_step(const t8_glue_t *g, uint8_t step) {
    if (g->step_loop_len == 1U || g->step_loop_len == 2U || g->step_loop_len == 4U) {
        return (uint8_t)((g->loop_anchor + (step % g->step_loop_len)) & 63U);
    }
    return (uint8_t)(step & 63U);
}
