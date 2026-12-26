#ifndef FX_PEDAL_H
#define FX_PEDAL_H

#include <stdint.h>

typedef enum {
    FX_MOD_CHORUS = 0,
    FX_MOD_FLANGER,
    FX_MOD_PHASER
} fx_mod_mode_t;

typedef struct {
    float comp_amt;
    fx_mod_mode_t mod_mode;
    float mod_mix;
    float delay_mix;
    float delay_fb;
    float reverb_mix;

    float comp_env;
    float mod_phase;
    float mod_buf[1024];
    float dly_buf[16384];
    float rev_buf[4096];
    float dly_lp;
    uint32_t mod_idx;
    uint32_t dly_idx;
    uint32_t rev_idx;
    uint32_t quiet_samples;
} fx_pedal_t;

void fx_pedal_init(fx_pedal_t *fx);
void fx_pedal_process(fx_pedal_t *fx, float *buf, uint32_t frames, float sr);

#endif /* FX_PEDAL_H */
