#ifndef STRINGS_SEC_H
#define STRINGS_SEC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    STR_SIZE_PETIT_1_4 = 0,
    STR_SIZE_VIOLON_4_4,
    STR_SIZE_ALTO,
    STR_SIZE_VIOLONCELLE,
    STR_SIZE_COUNT
} str_size_t;

typedef enum {
    STR_ART_ARCHET = 0,
    STR_ART_PIZZICATO,
    STR_ART_SPICCATO,
    STR_ART_TREMOLO,
    STR_ART_CHEVALET,
    STR_ART_COUNT
} str_art_t;

typedef struct {
    str_size_t size;
    str_art_t art;
    uint8_t section_x4;
    float rosin;
    float brightness;
    float level;
} str_params_t;

typedef struct {
    float sample_rate;
    float inv_sr;
    str_params_t params;

    uint8_t gate;
    float base_note;
    float velocity;
    float phase[4];
    float env[4];
    float trem_phase;

    uint32_t grain_lfsr;
    float f3_ic1;
    float f3_ic2;
} strings_sec_t;

void strings_sec_init(strings_sec_t *st, float sample_rate);
void strings_sec_note_on(strings_sec_t *st, uint8_t midi_note, float velocity);
void strings_sec_note_off(strings_sec_t *st);
void strings_sec_process(strings_sec_t *st, float *out, uint32_t frames);

#ifdef __cplusplus
}
#endif

#endif
