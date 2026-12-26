#ifndef ORGANIC_BS_H
#define ORGANIC_BS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BS_MODEL_HOUSE_INFRA = 0,
    BS_MODEL_JAZZ,
    BS_MODEL_ROCK_MEDIATEUR,
    BS_MODEL_AMPLI_1X15,
    BS_MODEL_TB303_SAW,
    BS_MODEL_TB303_SQR,
    BS_MODEL_COUNT
} bs_model_t;

typedef enum {
    BS_ART_DOIGT = 0,
    BS_ART_MEDIATEUR,
    BS_ART_SLAP,
    BS_ART_PAUME,
    BS_ART_FRETLESS,
    BS_ART_COUNT
} bs_articulation_t;

typedef enum {
    BS_AMP_DI = 0,
    BS_AMP_LAMPE_8X10,
    BS_AMP_B15_1X15,
    BS_AMP_TRANS_4X10,
    BS_AMP_DUB_2X15,
    BS_AMP_COUNT
} bs_amp_t;

typedef enum {
    BS_DRIVE_CLAIR = 0,
    BS_DRIVE_OVERDRIVE,
    BS_DRIVE_FUZZ,
    BS_DRIVE_COUNT
} bs_drive_t;

typedef struct {
    bs_model_t model;
    bs_articulation_t art;
    bs_amp_t amp;
    bs_drive_t drive;

    float cutoff_hz;
    float resonance;
    float drive_amt;
    float sub1_mix;
    float sub2_mix;
    float attack_bloom;
    float wood_thump;
    float slide_ms;
    float wah_auto;
    float rotation;
} bs_params_t;

typedef struct {
    float sample_rate;
    float inv_sr;

    bs_params_t params;

    uint8_t gate;
    uint8_t accent;
    float cur_note;
    float target_note;
    float velocity;

    double phase_main;
    double phase_sub1;
    double phase_sub2;

    float amp_env;
    float bloom_env;
    float wah_env;

    float thump_phase;
    float thump_freq;
    float thump_env;

    float ap1_x1, ap1_y1;
    float ap2_x1, ap2_y1;

    float xover_lp1;
    float xover_lp2;

    float svf_ic1;
    float svf_ic2;
    float cab_lp;
    float cab_hp;
    float cab_x1;

    float rot_phase;
} organic_bs_t;

void organic_bs_default_params(bs_params_t *p);
void organic_bs_init(organic_bs_t *bs, float sample_rate);
void organic_bs_note_on(organic_bs_t *bs, uint8_t midi_note, float velocity,
                        uint8_t slide, uint8_t accent);
void organic_bs_note_off(organic_bs_t *bs);
void organic_bs_process(organic_bs_t *bs, float *out, uint32_t frames);

#ifdef __cplusplus
}
#endif

#endif /* ORGANIC_BS_H */
