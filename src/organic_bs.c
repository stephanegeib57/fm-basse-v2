#include "organic_bs.h"

#include <string.h>

#define BS_TWO_PI 6.28318530717958647692f
#define BS_SILENCE_EPS 1.0e-5f

static inline float bs_clampf(float x, float lo, float hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

static inline float bs_fast_sin_turn(float p) {
    p -= (float)(int32_t)p;
    if (p < 0.0f) {
        p += 1.0f;
    }
    float x = (p <= 0.5f) ? (p * 2.0f) : ((p - 1.0f) * 2.0f);
    float abs_x = (x < 0.0f) ? -x : x;
    float y = 4.0f * x * (1.0f - abs_x);
    return 0.225f * (y * ((y < 0.0f) ? -y : y) - y) + y;
}

static inline float bs_fast_exp2(float x) {
    x = bs_clampf(x, -120.0f, 120.0f);
    int32_t i = (int32_t)x;
    if (x < (float)i) {
        i -= 1;
    }
    float f = x - (float)i;
    float poly = 1.0f + f * (0.69314718f + f * (0.24022651f + f * 0.05550411f));

    union {
        uint32_t u;
        float fl;
    } scale;
    scale.u = (uint32_t)(i + 127) << 23;
    return scale.fl * poly;
}

static inline float bs_fast_exp(float x) {
    return bs_fast_exp2(x * 1.4426950408889634f);
}

static inline float bs_fast_tanh(float x) {
    if (x <= -3.0f) {
        return -1.0f;
    }
    if (x >= 3.0f) {
        return 1.0f;
    }
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

static inline float bs_midi_to_hz(float note) {
    return 440.0f * bs_fast_exp2((note - 69.0f) * (1.0f / 12.0f));
}

static inline float bs_ms_to_coeff(float ms, float sr) {
    if (ms <= 0.1f) {
        return 0.0f;
    }
    return bs_fast_exp(-1000.0f / (ms * sr));
}

static inline float bs_allpass1(float x, float a, float *x1, float *y1) {
    float y = a * x + *x1 - a * *y1;
    *x1 = x;
    *y1 = y;
    return y;
}

void organic_bs_default_params(bs_params_t *p) {
    memset(p, 0, sizeof(*p));
    p->model = BS_MODEL_HOUSE_INFRA;
    p->art = BS_ART_DOIGT;
    p->amp = BS_AMP_B15_1X15;
    p->drive = BS_DRIVE_CLAIR;
    p->cutoff_hz = 620.0f;
    p->resonance = 0.25f;
    p->drive_amt = 0.18f;
    p->sub1_mix = 0.55f;
    p->sub2_mix = 0.20f;
    p->attack_bloom = 0.35f;
    p->wood_thump = 0.30f;
    p->slide_ms = 55.0f;
    p->wah_auto = 0.0f;
    p->rotation = 0.0f;
}

void organic_bs_init(organic_bs_t *bs, float sample_rate) {
    memset(bs, 0, sizeof(*bs));
    bs->sample_rate = (sample_rate >= 8000.0f) ? sample_rate : 48000.0f;
    bs->inv_sr = 1.0f / bs->sample_rate;
    bs->cur_note = 36.0f;
    bs->target_note = 36.0f;
    organic_bs_default_params(&bs->params);
}

void organic_bs_note_on(organic_bs_t *bs, uint8_t midi_note, float velocity,
                        uint8_t slide, uint8_t accent) {
    bs->target_note = (float)midi_note;
    if (!slide || !bs->gate) {
        bs->cur_note = (float)midi_note;
        bs->bloom_env = 1.0f;
        bs->wah_env = 1.0f;
        bs->thump_phase = 0.0f;
        bs->thump_freq = (bs->params.art == BS_ART_SLAP) ? 185.0f : 140.0f;
        bs->thump_env = (bs->params.art == BS_ART_PAUME) ? 0.55f : 1.0f;
    }
    bs->velocity = bs_clampf(velocity, 0.05f, 1.0f);
    bs->accent = accent ? 1U : 0U;
    bs->gate = 1U;
}

void organic_bs_note_off(organic_bs_t *bs) {
    bs->gate = 0U;
}

static float bs_osc_sample(const organic_bs_t *bs, float p) {
    float saw = 2.0f * p - 1.0f;
    float sqr = (p < 0.5f) ? 1.0f : -1.0f;
    float sine = bs_fast_sin_turn(p);

    switch (bs->params.model) {
    case BS_MODEL_HOUSE_INFRA:
        return 0.55f * sine + 0.35f * saw + 0.10f * sqr;
    case BS_MODEL_JAZZ:
        return 0.45f * saw + 0.35f * sine + 0.20f * sqr;
    case BS_MODEL_ROCK_MEDIATEUR:
        return 0.72f * saw + 0.28f * sqr;
    case BS_MODEL_AMPLI_1X15:
        return 0.50f * saw + 0.30f * sqr + 0.20f * sine;
    case BS_MODEL_TB303_SAW:
        return saw;
    case BS_MODEL_TB303_SQR:
        return sqr;
    default:
        return saw;
    }
}

void organic_bs_process(organic_bs_t *bs, float *out, uint32_t frames) {
    const bs_params_t *p = &bs->params;

    float release_ms = 110.0f;
    float art_bright = 1.0f;
    if (p->art == BS_ART_MEDIATEUR) {
        art_bright = 1.38f;
        release_ms = 85.0f;
    } else if (p->art == BS_ART_SLAP) {
        art_bright = 1.65f;
        release_ms = 95.0f;
    } else if (p->art == BS_ART_PAUME) {
        art_bright = 0.52f;
        release_ms = 42.0f;
    } else if (p->art == BS_ART_FRETLESS) {
        art_bright = 0.90f;
        release_ms = 165.0f;
    }

    float atk_coeff = bs_ms_to_coeff((p->art == BS_ART_FRETLESS) ? 14.0f : 3.0f, bs->sample_rate);
    float rel_coeff = bs_ms_to_coeff(release_ms, bs->sample_rate);
    float bloom_coeff = bs_ms_to_coeff(32.0f, bs->sample_rate);
    float thump_coeff = bs_ms_to_coeff(16.0f, bs->sample_rate);
    float wah_coeff = bs_ms_to_coeff(120.0f, bs->sample_rate);
    float slide_ms = (p->art == BS_ART_FRETLESS && p->slide_ms < 45.0f) ? 45.0f : p->slide_ms;
    float slide_coeff = bs_ms_to_coeff(slide_ms, bs->sample_rate);

    float ap_a = 0.08f;
    if (p->model == BS_MODEL_ROCK_MEDIATEUR) {
        ap_a = 0.24f;
    } else if (p->model == BS_MODEL_AMPLI_1X15) {
        ap_a = 0.17f;
    } else if (p->model == BS_MODEL_JAZZ) {
        ap_a = 0.05f;
    }

    float xover_c = 1.0f - bs_fast_exp(-BS_TWO_PI * 110.0f * bs->inv_sr);

    float cab_lp_hz = 4200.0f;
    float cab_hp_hz = 28.0f;
    if (p->amp == BS_AMP_LAMPE_8X10) {
        cab_lp_hz = 2600.0f;
        cab_hp_hz = 42.0f;
    } else if (p->amp == BS_AMP_B15_1X15) {
        cab_lp_hz = 1950.0f;
        cab_hp_hz = 38.0f;
    } else if (p->amp == BS_AMP_TRANS_4X10) {
        cab_lp_hz = 3400.0f;
        cab_hp_hz = 48.0f;
    } else if (p->amp == BS_AMP_DUB_2X15) {
        cab_lp_hz = 780.0f;
        cab_hp_hz = 26.0f;
    }
    float cab_lp_c = 1.0f - bs_fast_exp(-BS_TWO_PI * cab_lp_hz * bs->inv_sr);
    float cab_hp_c = bs_fast_exp(-BS_TWO_PI * cab_hp_hz * bs->inv_sr);

    for (uint32_t i = 0; i < frames; ++i) {
        bs->cur_note = bs->target_note + (bs->cur_note - bs->target_note) * slide_coeff;

        float target_amp = bs->gate ? bs->velocity * (bs->accent ? 1.25f : 1.0f) : 0.0f;
        float env_c = bs->gate ? atk_coeff : rel_coeff;
        bs->amp_env = target_amp + (bs->amp_env - target_amp) * env_c;
        bs->bloom_env *= bloom_coeff;
        bs->thump_env *= thump_coeff;
        bs->wah_env *= wah_coeff;

        if (!bs->gate && bs->amp_env < BS_SILENCE_EPS && bs->thump_env < BS_SILENCE_EPS) {
            bs->amp_env = 0.0f;
            bs->thump_env = 0.0f;
            out[i] = 0.0f;
            continue;
        }

        float bloom_semitones = bs->bloom_env * p->attack_bloom * 0.48f;
        float freq = bs_midi_to_hz(bs->cur_note + bloom_semitones);

        bs->phase_main += (double)(freq * bs->inv_sr);
        bs->phase_sub1 += (double)(freq * 0.5f * bs->inv_sr);
        bs->phase_sub2 += (double)(freq * 0.25f * bs->inv_sr);
        if (bs->phase_main >= 1.0) {
            bs->phase_main -= 1.0;
        }
        if (bs->phase_sub1 >= 1.0) {
            bs->phase_sub1 -= 1.0;
        }
        if (bs->phase_sub2 >= 1.0) {
            bs->phase_sub2 -= 1.0;
        }

        float body = bs_osc_sample(bs, (float)bs->phase_main);
        body = bs_allpass1(body, ap_a, &bs->ap1_x1, &bs->ap1_y1);
        body = bs_allpass1(body, ap_a * 0.65f, &bs->ap2_x1, &bs->ap2_y1);

        bs->thump_freq = 64.0f + (bs->thump_freq - 64.0f) * thump_coeff;
        bs->thump_phase += bs->thump_freq * bs->inv_sr;
        if (bs->thump_phase >= 1.0f) {
            bs->thump_phase -= 1.0f;
        }
        float thump = bs_fast_sin_turn(bs->thump_phase) * bs->thump_env * p->wood_thump * 0.55f;

        float subs = bs_fast_sin_turn((float)bs->phase_sub1) * p->sub1_mix
                   + bs_fast_sin_turn((float)bs->phase_sub2) * p->sub2_mix;

        float sig = (body * bs->amp_env) + thump;

        float cutoff = p->cutoff_hz * art_bright * (1.0f + bs->bloom_env * 0.85f);
        if (p->wah_auto > 0.001f) {
            cutoff *= (1.0f + p->wah_auto * 2.4f * bs->wah_env);
        }
        cutoff = bs_clampf(cutoff, 55.0f, bs->sample_rate * 0.42f);
        float g = bs_clampf(3.14159265f * cutoff * bs->inv_sr, 0.002f, 0.85f);
        float k = 2.0f - 1.85f * bs_clampf(p->resonance, 0.0f, 0.95f);
        float a1 = 1.0f / (1.0f + g * (g + k));
        float a2 = g * a1;
        float a3 = g * a2;
        float v3 = sig - bs->svf_ic2;
        float v1 = a1 * bs->svf_ic1 + a2 * v3;
        float v2 = bs->svf_ic2 + a2 * bs->svf_ic1 + a3 * v3;
        bs->svf_ic1 = 2.0f * v1 - bs->svf_ic1;
        bs->svf_ic2 = 2.0f * v2 - bs->svf_ic2;

        float full = v2 + subs * bs->amp_env;

        float drv = 1.0f + p->drive_amt * 7.5f;
        if (p->drive == BS_DRIVE_OVERDRIVE) {
            full = bs_fast_tanh(full * drv * 0.65f);
        } else if (p->drive == BS_DRIVE_FUZZ) {
            bs->xover_lp1 += xover_c * (full - bs->xover_lp1);
            bs->xover_lp2 += xover_c * (bs->xover_lp1 - bs->xover_lp2);
            float low_clean = bs->xover_lp2;
            float high_band = full - low_clean;
            high_band = bs_fast_tanh(high_band * drv * 1.65f);
            full = low_clean + high_band * 0.72f;
        }

        bs->cab_lp += cab_lp_c * (full - bs->cab_lp);
        float hp = cab_hp_c * (bs->cab_hp + bs->cab_lp - bs->cab_x1);
        bs->cab_x1 = bs->cab_lp;
        bs->cab_hp = hp;

        if (p->rotation > 0.001f) {
            bs->rot_phase += 5.2f * bs->inv_sr;
            if (bs->rot_phase >= 1.0f) {
                bs->rot_phase -= 1.0f;
            }
            float lfo = 0.5f + 0.5f * bs_fast_sin_turn(bs->rot_phase);
            hp *= (1.0f - p->rotation * 0.35f * lfo);
        }

        out[i] = bs_fast_tanh(hp * 0.90f);
    }
}
