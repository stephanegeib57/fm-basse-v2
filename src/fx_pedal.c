#include "fx_pedal.h"
#include <string.h>

#define FX_SILENCE_EPS 1.0e-5f

static inline float fx_sin(float p) {
    p -= (float)(int32_t)p;
    if (p < 0.0f) p += 1.0f;
    float x = (p <= 0.5f) ? (p * 2.0f) : ((p - 1.0f) * 2.0f);
    float ax = (x < 0.0f) ? -x : x;
    float y = 4.0f * x * (1.0f - ax);
    return 0.225f * (y * ((y < 0.0f) ? -y : y) - y) + y;
}

void fx_pedal_init(fx_pedal_t *fx) {
    memset(fx, 0, sizeof(*fx));
    fx->comp_amt = 0.28f;
    fx->mod_mode = FX_MOD_CHORUS;
    fx->mod_mix = 0.14f;
    fx->delay_mix = 0.16f;
    fx->delay_fb = 0.34f;
    fx->reverb_mix = 0.18f;
}

void fx_pedal_process(fx_pedal_t *fx, float *buf, uint32_t frames, float sr) {
    float inv_sr = 1.0f / ((sr >= 8000.0f) ? sr : 48000.0f);

    for (uint32_t i = 0; i < frames; ++i) {
        float x = buf[i];
        float ax = (x < 0.0f) ? -x : x;

        /* Compresseur optique */
        float coeff = (ax > fx->comp_env) ? 0.9965f : 0.9994f;
        fx->comp_env = ax + (fx->comp_env - ax) * coeff;
        float gain = 1.0f / (1.0f + fx->comp_amt * fx->comp_env * 2.2f);
        x *= gain;

        /* Chorus / Flanger / Phaser */
        fx->mod_phase += ((fx->mod_mode == FX_MOD_FLANGER) ? 0.45f : 1.15f) * inv_sr;
        if (fx->mod_phase >= 1.0f) fx->mod_phase -= 1.0f;
        float lfo = 0.5f + 0.5f * fx_sin(fx->mod_phase);
        uint32_t tap = (fx->mod_mode == FX_MOD_FLANGER) ? (uint32_t)(32.0f + lfo * 140.0f)
                     : ((fx->mod_mode == FX_MOD_PHASER) ? (uint32_t)(8.0f + lfo * 36.0f)
                                                        : (uint32_t)(240.0f + lfo * 320.0f));
        fx->mod_buf[fx->mod_idx] = x;
        float m = fx->mod_buf[(fx->mod_idx - tap) & 1023U];
        fx->mod_idx = (fx->mod_idx + 1U) & 1023U;
        x = x * (1.0f - fx->mod_mix * 0.45f) + ((fx->mod_mode == FX_MOD_PHASER) ? -m : m) * fx->mod_mix;

        /* Delai filtre */
        float d = fx->dly_buf[fx->dly_idx];
        fx->dly_lp += 0.25f * (d - fx->dly_lp);
        fx->dly_buf[fx->dly_idx] = x + fx->dly_lp * fx->delay_fb;
        fx->dly_idx = (fx->dly_idx + 1U) & 16383U;
        x += fx->dly_lp * fx->delay_mix;

        /* Reverbe courte avec coupure stricte sous 1e-5f */
        float r = fx->rev_buf[fx->rev_idx];
        float r_abs = (r < 0.0f) ? -r : r;
        if (ax < FX_SILENCE_EPS && r_abs < FX_SILENCE_EPS) {
            if (fx->quiet_samples < 512U) {
                fx->quiet_samples++;
            } else {
                memset(fx->rev_buf, 0, sizeof(fx->rev_buf));
                buf[i] = 0.0f;
                continue;
            }
        } else {
            fx->quiet_samples = 0U;
        }

        float r_next = x * 0.45f + r * 0.52f;
        fx->rev_buf[fx->rev_idx] = (r_next < FX_SILENCE_EPS && r_next > -FX_SILENCE_EPS) ? 0.0f : r_next;
        fx->rev_idx = (fx->rev_idx + 1U) & 4095U;
        buf[i] = x + r * fx->reverb_mix;
    }
}
