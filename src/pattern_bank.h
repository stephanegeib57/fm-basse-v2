#ifndef PATTERN_BANK_H
#define PATTERN_BANK_H

#include <stdint.h>

typedef struct {
    uint8_t bytes[256];
} pattern_slot_t;

typedef struct {
    pattern_slot_t slots[16];
} pattern_bank_t;

void pattern_bank_init(pattern_bank_t *b);
void pattern_bank_copy(pattern_bank_t *b, uint8_t src, uint8_t dst);

#endif /* PATTERN_BANK_H */
