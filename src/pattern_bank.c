#include "pattern_bank.h"
#include <string.h>

void pattern_bank_init(pattern_bank_t *b) {
    memset(b, 0, sizeof(*b));
}

void pattern_bank_copy(pattern_bank_t *b, uint8_t src, uint8_t dst) {
    if (src < 16U && dst < 16U) {
        memcpy(&b->slots[dst], &b->slots[src], sizeof(pattern_slot_t));
    }
}
