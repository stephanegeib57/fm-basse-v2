#include "preset_store.h"
#include <string.h>

uint32_t preset_crc32(const uint8_t *data, uint32_t len) {
    uint32_t crc = 0xFFFFFFFFU;
    for (uint32_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (uint32_t b = 0; b < 8U; ++b) {
            crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320U) : (crc >> 1);
        }
    }
    return ~crc;
}

void preset_store_save(preset_store_t *ps, uint8_t idx, const uint8_t data[124]) {
    if (idx >= 8U) return;
    memcpy(ps->slots[idx].payload, data, 124U);
    ps->slots[idx].crc32 = preset_crc32(data, 124U);
}

uint8_t preset_store_load(const preset_store_t *ps, uint8_t idx, uint8_t out[124]) {
    if (idx >= 8U) return 0U;
    if (preset_crc32(ps->slots[idx].payload, 124U) != ps->slots[idx].crc32) return 0U;
    memcpy(out, ps->slots[idx].payload, 124U);
    return 1U;
}
