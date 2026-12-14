/* Full-screen image windows. */
#include "ui/FullscreenImages.h"

static void Draw(const FullscreenImageState *s, const FullscreenImageOperations *o,
    int32_t image)
{
    o->clear(o->userData);
    o->image(o->userData, image, *s->originX, *s->originY);
}

void FullscreenImageE4Draw(const FullscreenImageState *s,
    const FullscreenImageOperations *o)
{
    Draw(s, o, *s->imageE4);
}

void FullscreenImageDcDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o)
{
    Draw(s, o, *s->imageDc);
}

void FullscreenImageD4Draw(const FullscreenImageState *s,
    const FullscreenImageOperations *o)
{
    Draw(s, o, *s->imageD4);
}
