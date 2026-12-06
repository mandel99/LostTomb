/* Full-screen image windows. */
#include "pharaoh/ui/fullscreen_images.h"

static void draw(const PharaohFullscreenImageState *s, const PharaohFullscreenImageOperations *o,
    int32_t image)
{
    o->clear(o->user_data);
    o->image(o->user_data, image, *s->origin_x, *s->origin_y);
}

void pharaoh_fullscreen_image_e4_draw(const PharaohFullscreenImageState *s,
    const PharaohFullscreenImageOperations *o)
{
    draw(s, o, *s->image_e4);
}

void pharaoh_fullscreen_image_dc_draw(const PharaohFullscreenImageState *s,
    const PharaohFullscreenImageOperations *o)
{
    draw(s, o, *s->image_dc);
}

void pharaoh_fullscreen_image_d4_draw(const PharaohFullscreenImageState *s,
    const PharaohFullscreenImageOperations *o)
{
    draw(s, o, *s->image_d4);
}
