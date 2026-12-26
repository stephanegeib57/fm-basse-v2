#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "organic_bs.h"
#include "strings_sec.h"
#include "drum_808_909.h"
#include "t8_glue.h"
#include "fx_pedal.h"
#include "midi_sync.h"
#include "preset_store.h"

static uint32_t g_ticks = 0U;
static void on_tick(void *ctx) { (void)ctx; g_ticks++; }

static void put_u16(FILE *f, uint16_t v) { fwrite(&v, 2, 1, f); }
static void put_u32(FILE *f, uint32_t v) { fwrite(&v, 4, 1, f); }

int main(void) {
    const uint32_t sr = 48000U;
    float b[64], s[64], d[64], kick[64], mix[64];

    midi_sync_t sync;
    midi_sync_init(&sync);
    midi_sync_rx_byte(&sync, 0xFAU, on_tick, NULL, NULL);
    for (int i = 0; i < 24; ++i) {
        midi_sync_rx_byte(&sync, 0xF8U, on_tick, NULL, NULL);
    }
    midi_sync_rx_byte(&sync, 0xFCU, on_tick, NULL, NULL);
    midi_sync_rx_byte(&sync, 0xF8U, on_tick, NULL, NULL);
    midi_sync_rx_byte(&sync, 0xFBU, on_tick, NULL, NULL);
    midi_sync_rx_byte(&sync, 0xF8U, on_tick, NULL, NULL);
    assert(g_ticks == 25U);

    preset_store_t ps;
    memset(&ps, 0, sizeof(ps));
    uint8_t in[124], out[124];
    for (uint8_t idx = 0; idx < 8U; ++idx) {
        memset(in, idx + 10U, sizeof(in));
        preset_store_save(&ps, idx, in);
        assert(preset_store_load(&ps, idx, out) == 1U);
        assert(memcmp(in, out, sizeof(in)) == 0);
    }
    ps.slots[3].payload[0] ^= 0xFFU;
    assert(preset_store_load(&ps, 3U, out) == 0U);

    strings_sec_t st;
    strings_sec_init(&st, (float)sr);
    st.params.art = STR_ART_PIZZICATO;
    strings_sec_note_on(&st, 69U, 0.9f);
    strings_sec_process(&st, s, 64U);
    assert(st.f3_ic1 == 0.0f && st.f3_ic2 == 0.0f);
    strings_sec_note_off(&st);
    for (int blk = 0; blk < 400; ++blk) {
        strings_sec_process(&st, s, 64U);
    }
    assert(s[63] == 0.0f);

    organic_bs_t bs;
    drum_808_909_t drm;
    t8_glue_t glue;
    fx_pedal_t fx;
    organic_bs_init(&bs, (float)sr);
    bs.params.model = BS_MODEL_HOUSE_INFRA;
    bs.params.drive = BS_DRIVE_FUZZ;
    bs.params.drive_amt = 0.35f;
    drum_init(&drm, (float)sr);
    t8_glue_init(&glue);
    fx_pedal_init(&fx);

    const uint32_t total = sr * 2U;
    FILE *f = fopen("test_mix.wav", "wb");
    assert(f != NULL);
    fwrite("RIFF", 1, 4, f);
    put_u32(f, 36U + total * 2U);
    fwrite("WAVEfmt ", 1, 8, f);
    put_u32(f, 16U);
    put_u16(f, 1U);
    put_u16(f, 1U);
    put_u32(f, sr);
    put_u32(f, sr * 2U);
    put_u16(f, 2U);
    put_u16(f, 16U);
    fwrite("data", 1, 4, f);
    put_u32(f, total * 2U);

    for (uint32_t pos = 0; pos < total; pos += 64U) {
        if (pos % 24000U == 0U) drum_trigger(&drm, DRUM_BD, 0.95f);
        if (pos == 0U)     organic_bs_note_on(&bs, 33U, 1.00f, 0U, 1U);
        if (pos == 18048U) organic_bs_note_on(&bs, 36U, 0.90f, 1U, 0U);
        if (pos == 48000U) organic_bs_note_on(&bs, 31U, 0.95f, 0U, 1U);
        if (pos == 78016U) organic_bs_note_off(&bs);

        organic_bs_process(&bs, b, 64U);
        drum_process(&drm, d, kick, 64U);
        for (uint32_t i = 0; i < 64U; ++i) {
            float sc = t8_glue_duck_gain(&glue, kick[i]);
            mix[i] = b[i] * sc + d[i] * 0.65f;
        }
        fx_pedal_process(&fx, mix, 64U, (float)sr);

        for (uint32_t i = 0; i < 64U; ++i) {
            float v = mix[i] > 1.0f ? 1.0f : (mix[i] < -1.0f ? -1.0f : mix[i]);
            put_u16(f, (uint16_t)(int16_t)(v * 32767.0f));
        }
    }
    fclose(f);
    puts("OK : MIDI MX-1, CRC32, Pizzicato f3, silence et test_mix.wav valides.");
    return 0;
}
