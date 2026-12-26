#include "ui_font.h"

const uint8_t *ui_font_glyph(char ch) {
    static const uint8_t blank[5] = { 0, 0, 0, 0, 0 };
    static const uint8_t solid[5] = { 0x7FU, 0x41U, 0x41U, 0x41U, 0x7FU };
    return (ch == ' ') ? blank : solid;
}
