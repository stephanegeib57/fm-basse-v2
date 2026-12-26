#include "drum_808_909.h"
#include <string.h>

static inline float drm_sin(float p) {
    p -= (float)(int32_t)p;
    if (p < 0.0f) p += 1.0f;
    float x = (p <= 0.5f) ? (p * 2.0f) : ((p - 1.0f) * 2.0f);
    float ax = (x < 0.0f) ? -x : x;
    float y = 4.0f * x * (1.0f - ax);
    return 0.225f * (y * ((y < 0.0f) ? -y : y) - y) + y;
}

void drum_init(drum_808_909_t *d, float sr) {
    memset(d, 0, sizeof(*d));
    d->sr = (sr >= 8000.0f) ? sr : 48000.0f;
    d->inv_sr = 1.0f / d->sr;
    d->kit = DRUM_KIT_909;
    d->bd_freq = 52.0f;
    d->lfsr = 0x13579BDFU;
}

void drum_trigger(drum_808_909_t *d, uint8_t voice, float vel) {
    if (voice >= DRUM_VOICES) return;
    d->env[voice] = (vel > 1.0f) ? 1.0f : ((vel < 0.05f) ? 0.05f : vel);
    d->phase[voice] = 0.0f;
    if (voice == DRUM_BD) {
        d->bd_freq = (d->kit == DRUM_KIT_909) ? 168.0f : 128.0f;
    } else if (voice == DRUM_CH) {
        d->env[DRUM_OH] *= 0.15f;
    }
}

void drum_process(drum_808_909_t *d, float *out, float *kick_env_out, uint32_t frames) {
    static const float dec[DRUM_VOICES] = {
        0.99982f, 0.99945f, 0.99938f, 0.99870f, 0.99968f, 0.99890f
    };
    for (uint32_t i = 0; i < frames; ++i) {
        uint32_t b = ((d->lfsr >> 0) ^ (d->lfsr >> 1) ^ (d->lfsr >> 21) ^ (d->lfsr >> 31)) & 1U;
        d->lfsr = (d->lfsr >> 1) | (b << 31);
        float nz = (float)(int32_t)(d->lfsr & 0xFFFFU) / 32768.0f - 1.0f;

        float target_f = (d->kit == DRUM_KIT_909) ? 54.0f : 44.0f;
        d->bd_freq = target_f + (d->bd_freq - target_f) * 0.9965f;
        d->phase[DRUM_BD] += d->bd_freq * d->inv_sr;
        float bd = drm_sin(d->phase[DRUM_BD]) * d->env[DRUM_BD];

        d->phase[DRUM_SD] += 185.0f * d->inv_sr;
        float sd = (0.45f * drm_sin(d->phase[DRUM_SD]) + 0.55f * nz) * d->env[DRUM_SD] * 0.65f;
        float cp = nz * d->env[DRUM_CP] * 0.55f;
        float ch = nz * d->env[DRUM_CH] * 0.35f;
        float oh = nz * d->env[DRUM_OH] * 0.35f;
        d->phase[DRUM_RS] += 1180.0f * d->inv_sr;
        float rs = drm_sin(d->phase[DRUM_RS]) * d->env[DRUM_RS] * 0.45f;

        if (kick_env_out) kick_env_out[i] = d->env[DRUM_BD];
        for (int v = 0; v < DRUM_VOICES; ++v) {
            d->env[v] *= dec[v];
            if (d->env[v] < 1.0e-5f) d->env[v] = 0.0f;
        }
        out[i] = bd + sd + cp + ch + oh + rs;
    }
}
