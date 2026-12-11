#include "pharaoh/rendering/preview_wrappers.h"
#include "pharaoh/monuments/monument_objects.h"
#include <string.h>

/* 0x005456E0 */
void pharaoh_preview_draw_tiles_a7(const PharaohPreviewBindings *c,void *receiver)
{
    const PharaohSmallRoyalTombObject *const tomb=receiver;
    c->draw_tiles(receiver,tomb->parts,0xa7);
}

/* 0x00558B80 */
void pharaoh_preview_draw_tiles_9e(const PharaohPreviewBindings *c,void *receiver)
{
    const PharaohMediumRoyalTombObject *const tomb=receiver;
    c->draw_tiles(receiver,tomb->parts,0x9e);
}

/* 0x00555E20 */
void pharaoh_preview_draw_tiles_1b5(const PharaohPreviewBindings *c,void *receiver)
{
    const PharaohLargeRoyalTombObject *const tomb=receiver;
    c->draw_tiles(receiver,tomb->parts,0x1b5);
}

/* 0x0054F410 */
void pharaoh_preview_draw_tiles_201(const PharaohPreviewBindings *c,void *receiver)
{
    const PharaohGrandRoyalTombObject *const tomb=receiver;
    c->draw_tiles(receiver,tomb->parts,0x201);
}

/* 0x00545F80 */
void *pharaoh_preview_construct(const PharaohPreviewBindings *c,void *receiver)
{
    c->construct_base(receiver);
    uint32_t vtable = (uint32_t)c->vtable;
    memcpy(receiver,&vtable,sizeof(vtable));
    return receiver;
}

/* 0x004CDF80 */
uintptr_t pharaoh_static_construct_object_a(const PharaohObjectStaticBindings *c)
{
    return c->construct_a(c->object_a);
}

/* 0x0053DA60 */
void *pharaoh_static_construct_sprite_object(const PharaohObjectStaticBindings *c)
{
    return c->construct_sprite(c->sprite_object);
}
