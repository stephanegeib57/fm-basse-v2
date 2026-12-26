#include "strings_sec.h"
#include <string.h>

#define STR_SILENCE_EPS 1.0e-5f

static inline float str_exp2(float x) {
    if (x < -120.0f) x = -120.0f;
    if (x > 120.0f) x = 120.0f;
    int32_t i = (int32_t)x;
    if (x < (float)i) i -= 1;
    float f = x - (float)i;
    float poly = 1.0f + f * (0.69314718f + f * (0.24022651f + f * 0.05550411f));
    union { uint32_t u; float fl; } sc;
    sc.u = (uint32_t)(i + 127) << 23;
    return sc.fl * poly;
}

static inline float str_exp(float x) {
    return str_exp2(x * 1.4426950408889634f);
}

static inline float str_sin_turn(float p) {
    p -= (float)(int32_t)p;
    if (p < 0.0f) p += 1.0f;
    float x = (p <= 0.5f) ? (p * 2.0f) : ((p - 1.0f) * 2.0f);
    float ax = (x < 0.0f) ? -x : x;
    float y = 4.0f * x * (1.0f - ax);
    return 0.225f * (y * ((y < 0.0f) ? -y : y) - y) + y;
}

static float str_f3_hz(str_size_t sz) {
    switch (sz) {
    case STR_SIZE_PETIT_1_4:   return 3450.0f;
    case STR_SIZE_VIOLON_4_4:  return 2650.0f;
    case STR_SIZE_ALTO:        return 1920.0f;
    case STR_SIZE_VIOLONCELLE: return 1180.0f;
    default:                   return 2650.0f;
    }
}

void strings_sec_init(strings_sec_t *st, float sample_rate) {
    memset(st, 0, sizeof(*st));
    st->sample_rate = (sample_rate >= 8000.0f) ? sample_rate : 48000.0f;
    st->inv_sr = 1.0f / st->sample_rate;
    st->params.size = STR_SIZE_VIOLON_4_4;
    st->params.art = STR_ART_ARCHET;
    st->params.section_x4 = 1U;
    st->params.rosin = 0.35f;
    st->params.brightness = 0.55f;
    st->params.level = 0.65f;
    st->base_note = 57.0f;
    st->grain_lfsr = 0x5A3C96E1U;
}

void strings_sec_note_on(strings_sec_t *st, uint8_t midi_note, float velocity) {
    st->base_note = (float)midi_note;
    st->velocity = (velocity < 0.05f) ? 0.05f : ((velocity > 1.0f) ? 1.0f : velocity);
    st->gate = 1U;
    if (st->params.art == STR_ART_PIZZICATO || st->params.art == STR_ART_SPICCATO) {
        for (int v = 0; v < 4; ++v) {
            st->env[v] = st->velocity;
        }
        if (st->params.art == STR_ART_PIZZICATO) {
            st->f3_ic1 = 0.0f;
            st->f3_ic2 = 0.0f;
        }
    }
}

void strings_sec_note_off(strings_sec_t *st) {
    st->gate = 0U;
}

void strings_sec_process(strings_sec_t *st, float *out, uint32_t frames) {
    static const float detune_st[4] = { 0.0f, -0.09f, 0.08f, 0.16f };
    const int voices = st->params.section_x4 ? 4 : 1;
    const int is_pizz = (st->params.art == STR_ART_PIZZICATO);

    float atk_ms = (st->params.art == STR_ART_ARCHET) ? 65.0f : 8.0f;
    float rel_ms = is_pizz ? 115.0f : ((st->params.art == STR_ART_SPICCATO) ? 75.0f : 190.0f);
    float atk_c = str_exp(-1000.0f / (atk_ms * st->sample_rate));
    float rel_c = str_exp(-1000.0f / (rel_ms * st->sample_rate));

    float f3 = str_f3_hz(st->params.size);
    float g = 3.14159265f * f3 * st->inv_sr;
    if (g > 0.72f) g = 0.72f;
    float k = 0.28f;
    float a1 = 1.0f / (1.0f + g * (g + k));
    float a2 = g * a1;
    float a3 = g * a2;

    for (uint32_t i = 0; i < frames; ++i) {
        float sum = 0.0f;
        float max_env = 0.0f;
        float target = (st->gate && !is_pizz && st->params.art != STR_ART_SPICCATO) ? st->velocity : 0.0f;

        for (int v = 0; v < voices; ++v) {
            float c = (target > st->env[v]) ? atk_c : rel_c;
            st->env[v] = target + (st->env[v] - target) * c;
            if (st->env[v] > max_env) max_env = st->env[v];

            float hz = 440.0f * str_exp2((st->base_note + detune_st[v] - 69.0f) * (1.0f / 12.0f));
            st->phase[v] += hz * st->inv_sr;
            if (st->phase[v] >= 1.0f) st->phase[v] -= 1.0f;

            float saw = 2.0f * st->phase[v] - 1.0f;
            float tri = 2.0f * ((st->phase[v] < 0.5f) ? (2.0f * st->phase[v]) : (2.0f - 2.0f * st->phase[v])) - 1.0f;
            float wave = (st->params.art == STR_ART_CHEVALET) ? (0.85f * saw - 0.15f * tri)
                       : (is_pizz ? (0.75f * tri + 0.25f * saw) : (0.55f * saw + 0.45f * tri));
            sum += wave * st->env[v];
        }

        if (max_env < STR_SILENCE_EPS) {
            for (int v = 0; v < 4; ++v) st->env[v] = 0.0f;
            st->f3_ic1 = 0.0f;
            st->f3_ic2 = 0.0f;
            st->grain_lfsr = 0x5A3C96E1U;
            out[i] = 0.0f;
            continue;
        }

        sum /= (float)voices;
        if (st->params.art == STR_ART_TREMOLO) {
            st->trem_phase += 11.5f * st->inv_sr;
            if (st->trem_phase >= 1.0f) st->trem_phase -= 1.0f;
            sum *= 0.65f + 0.35f * str_sin_turn(st->trem_phase);
        }

        float rosin_bp = 0.0f;
        if (!is_pizz && st->params.rosin > 0.001f) {
            uint32_t bit = ((st->grain_lfsr >> 0) ^ (st->grain_lfsr >> 2)
                          ^ (st->grain_lfsr >> 3) ^ (st->grain_lfsr >> 5)) & 1U;
            st->grain_lfsr = (st->grain_lfsr >> 1) | (bit << 31);
            float micro = ((float)(int32_t)(st->grain_lfsr & 0xFFFFU) / 32768.0f - 1.0f) * max_env;
            float v3 = micro - st->f3_ic2;
            float v1 = a1 * st->f3_ic1 + a2 * v3;
            float v2 = st->f3_ic2 + a2 * st->f3_ic1 + a3 * v3;
            st->f3_ic1 = 2.0f * v1 - st->f3_ic1;
            st->f3_ic2 = 2.0f * v2 - st->f3_ic2;
            float boost = (st->params.art == STR_ART_CHEVALET) ? 0.34f : 0.16f;
            rosin_bp = v1 * st->params.rosin * boost;
        }

        out[i] = (sum + rosin_bp) * st->params.level;
    }
}
