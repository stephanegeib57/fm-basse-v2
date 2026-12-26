#ifndef PRESET_STORE_H
#define PRESET_STORE_H

#include <stdint.h>

typedef struct {
    uint8_t payload[124];
    uint32_t crc32;
} preset_slot_t;

typedef struct {
    preset_slot_t slots[8];
} preset_store_t;

uint32_t preset_crc32(const uint8_t *data, uint32_t len);
void preset_store_save(preset_store_t *ps, uint8_t idx, const uint8_t data[124]);
uint8_t preset_store_load(const preset_store_t *ps, uint8_t idx, uint8_t out[124]);

#endif /* PRESET_STORE_H */
