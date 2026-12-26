#ifndef MIDI_SYNC_H
#define MIDI_SYNC_H

#include <stdint.h>

typedef struct {
    uint8_t running;
    uint32_t ppqn_ticks;
    uint8_t status;
    uint8_t data[2];
    uint8_t data_pos;
} midi_sync_t;

void midi_sync_init(midi_sync_t *m);
void midi_sync_rx_byte(midi_sync_t *m, uint8_t b,
                       void (*on_tick24)(void *),
                       void (*on_cc)(void *, uint8_t, uint8_t),
                       void *ctx);

#endif /* MIDI_SYNC_H */
