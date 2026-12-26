#include "midi_sync.h"

void midi_sync_init(midi_sync_t *m) {
    m->running = 0U;
    m->ppqn_ticks = 0U;
    m->status = 0U;
    m->data_pos = 0U;
}

void midi_sync_rx_byte(midi_sync_t *m, uint8_t b,
                       void (*on_tick24)(void *),
                       void (*on_cc)(void *, uint8_t, uint8_t),
                       void *ctx) {
    /* Messages temps reel Roland MX-1 DIN Out -> TRS Type A */
    if (b == 0xFAU) { m->running = 1U; m->ppqn_ticks = 0U; return; }
    if (b == 0xFBU) { m->running = 1U; return; }
    if (b == 0xFCU) { m->running = 0U; return; }
    if (b == 0xF8U) {
        if (m->running) {
            m->ppqn_ticks++;
            if (on_tick24) on_tick24(ctx);
        }
        return;
    }
    if (b & 0x80U) {
        m->status = b;
        m->data_pos = 0U;
        return;
    }
    if ((m->status & 0xF0U) == 0xB0U) {
        m->data[m->data_pos++] = b;
        if (m->data_pos >= 2U) {
            m->data_pos = 0U;
            if (on_cc) on_cc(ctx, m->data[0], m->data[1]);
        }
    }
}
