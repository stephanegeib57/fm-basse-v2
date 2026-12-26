#ifndef DRUM_808_909_H
#define DRUM_808_909_H

#include <stdint.h>

typedef enum {
    DRUM_KIT_808 = 0,
    DRUM_KIT_909
} drum_kit_t;

enum {
    DRUM_BD = 0,
    DRUM_SD,
    DRUM_CP,
    DRUM_CH,
    DRUM_OH,
    DRUM_RS,
    DRUM_VOICES
};

typedef struct {
    float sr;
    float inv_sr;
    drum_kit_t kit;
    float env[DRUM_VOICES];
    float phase[DRUM_VOICES];
    float bd_freq;
    uint32_t lfsr;
} drum_808_909_t;

void drum_init(drum_808_909_t *d, float sr);
void drum_trigger(drum_808_909_t *d, uint8_t voice, float vel);
void drum_process(drum_808_909_t *d, float *out, float *kick_env_out, uint32_t frames);

#endif /* DRUM_808_909_H */
