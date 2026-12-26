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

static inline float str_poly_blep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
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
    st->params.rosin = 0.22f;
    st->params.brightness = 0.45f;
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
    static const float detune_st[4] = { 0.0f, -0.07f, 0.06f, 0.13f };
    static const float vib_rate[4]  = { 5.4f, 5.1f, 5.7f, 5.3f };
    const int voices = st->params.section_x4 ? 4 : 1;
    const int is_pizz = (st->params.art == STR_ART_PIZZICATO);

    float atk_ms = (st->params.art == STR_ART_ARCHET) ? 95.0f : 10.0f;
    float rel_ms = is_pizz ? 130.0f : ((st->params.art == STR_ART_SPICCATO) ? 85.0f : 240.0f);
    float atk_c = str_exp(-1000.0f / (atk_ms * st->sample_rate));
    float rel_c = str_exp(-1000.0f / (rel_ms * st->sample_rate));

    /* Resonateur chevalet f3 */
    float f3 = str_f3_hz(st->params.size);
    float g = 3.14159265f * f3 * st->inv_sr;
    if (g > 0.72f) g = 0.72f;
    float k = 0.22f;
    float a1 = 1.0f / (1.0f + g * (g + k));
    float a2 = g * a1;
    float a3 = g * a2;

    /* Filtre de caisse bois (passe-bas doux + bosse medium selon gabarit) */
    float body_hz = (st->params.size == STR_SIZE_VIOLONCELLE) ? 240.0f
                  : ((st->params.size == STR_SIZE_ALTO) ? 360.0f : 480.0f);
    float lp_hz = (st->params.art == STR_ART_CHEVALET) ? 3800.0f : 2450.0f;
    float lp_c = 1.0f - str_exp(-6.2831853f * lp_hz * st->inv_sr);
    float bp_c = 1.0f - str_exp(-6.2831853f * body_hz * st->inv_sr);

    static float lp_state = 0.0f;
    static float body_state = 0.0f;
    static float vib_depth = 0.0f;

    for (uint32_t i = 0; i < frames; ++i) {
        float sum = 0.0f;
        float max_env = 0.0f;
        float target = (st->gate && !is_pizz && st->params.art != STR_ART_SPICCATO) ? st->velocity : 0.0f;

        st->trem_phase += st->inv_sr;
        if (st->trem_phase >= 1.0f) st->trem_phase -= 1.0f;

        float vib_target = (st->gate && !is_pizz) ? 0.14f : 0.0f;
        vib_depth += (vib_target - vib_depth) * (3.2f * st->inv_sr);

        for (int v = 0; v < voices; ++v) {
            float c = (target > st->env[v]) ? atk_c : rel_c;
            st->env[v] = target + (st->env[v] - target) * c;
            if (st->env[v] > max_env) max_env = st->env[v];

            float vib = str_sin_turn(st->trem_phase * vib_rate[v] + (float)v * 0.23f) * vib_depth;
            float hz = 440.0f * str_exp2((st->base_note + detune_st[v] + vib - 69.0f) * (1.0f / 12.0f));
            float dt = hz * st->inv_sr;
            st->phase[v] += dt;
            if (st->phase[v] >= 1.0f) st->phase[v] -= 1.0f;

            /* Dent de scie adoucie par PolyBLEP + fondamental sinusoidal boise */
            float saw = (2.0f * st->phase[v] - 1.0f) - str_poly_blep(st->phase[v], dt);
            float fund = str_sin_turn(st->phase[v]);
            float wave = (st->params.art == STR_ART_CHEVALET) ? (0.78f * saw + 0.22f * fund)
                       : (is_pizz ? (0.35f * saw + 0.65f * fund) : (0.58f * saw + 0.42f * fund));
            sum += wave * st->env[v];
        }

        if (max_env < STR_SILENCE_EPS) {
            for (int v = 0; v < 4; ++v) st->env[v] = 0.0f;
            st->f3_ic1 = 0.0f;
            st->f3_ic2 = 0.0f;
            lp_state = 0.0f;
            body_state = 0.0f;
            vib_depth = 0.0f;
            st->grain_lfsr = 0x5A3C96E1U;
            out[i] = 0.0f;
            continue;
        }

        sum /= (float)voices;

        /* Filtrage caisse de violon (coupe l'aigu 8-bit et gonfle le bois) */
        lp_state += lp_c * (sum - lp_state);
        body_state += bp_c * (lp_state - body_state);
        float woody = lp_state * 0.72f + body_state * 0.48f;

        if (st->params.art == STR_ART_TREMOLO) {
            woody *= 0.68f + 0.32f * str_sin_turn(st->trem_phase * 10.5f);
        }

        /* Micro-grain de colophane tres fin sur f3 (coupe en Pizzicato) */
        float rosin_bp = 0.0f;
        if (!is_pizz && st->params.rosin > 0.001f) {
            st->grain_lfsr = st->grain_lfsr * 1664525U + 1013904223U;
            float micro = ((float)(int32_t)(st->grain_lfsr >> 16) / 32768.0f - 1.0f) * max_env;
            float v3 = micro - st->f3_ic2;
            float v1 = a1 * st->f3_ic1 + a2 * v3;
            float v2 = st->f3_ic2 + a2 * st->f3_ic1 + a3 * v3;
            st->f3_ic1 = 2.0f * v1 - st->f3_ic1;
            st->f3_ic2 = 2.0f * v2 - st->f3_ic2;
            float boost = (st->params.art == STR_ART_CHEVALET) ? 0.14f : 0.055f;
            rosin_bp = v1 * st->params.rosin * boost;
        }

        out[i] = (woody + rosin_bp) * st->params.level;
    }
}

