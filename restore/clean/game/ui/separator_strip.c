#include "pharaoh/ui/separator_strip.h"

/* Complete C translation of Pharaoh.exe 0x00536BA0. */
void pharaoh_ui_separator_strip_draw(const PharaohWindowDrawOperations *o,
    int32_t image_base, int32_t x, int32_t y, int32_t width_blocks)
{
    int32_t middle = 0;
    for (int32_t i = 0; i < width_blocks; ++i) {
        int32_t image;
        if (i == 0) image = image_base + 0x2a;
        else if (i >= width_blocks - 1) image = image_base + 0x30;
        else image = image_base + 0x2b + middle++;
        o->sprite(o->user_data, image, x + i * 16, y);
        if (middle >= 5) middle = 0;
    }
}
