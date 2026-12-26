#include "ui_menu.h"

const char *ui_menu_label(uint8_t tab) {
    static const char *const labels[6] = { "BAS", "AMP", "FX", "COR", "RYT", "SEQ" };
    return labels[tab % 6U];
}
