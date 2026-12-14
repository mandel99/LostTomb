/* Full-screen image windows. */
#include "ui/FullscreenImages.h"

static void Draw(const FullscreenImageState *s, const FullscreenImageOperations *o,
    int32_t image)
{
    o->clear(o->userData);
    o->image(o->userData, image, *s->originX, *s->originY);
}

void FirstEndPictureDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o)
{
    Draw(s, o, *s->firstEndPicture);
}

void SecondEndPictureDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o)
{
    Draw(s, o, *s->secondEndPicture);
}

void ThirdEndPictureDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o)
{
    Draw(s, o, *s->thirdEndPicture);
}
