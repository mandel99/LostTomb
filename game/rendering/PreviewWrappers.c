#include "rendering/PreviewWrappers.h"
#include "monuments/MonumentObjects.h"
#include <string.h>

/* 0x005456E0 */
void PreviewDrawTilesA7(const PreviewBindings *c,void *receiver)
{
    const SmallRoyalTombObject *const tomb=receiver;
    c->drawTiles(receiver,tomb->parts,0xa7);
}

/* 0x00558B80 */
void PreviewDrawTiles9e(const PreviewBindings *c,void *receiver)
{
    const MediumRoyalTombObject *const tomb=receiver;
    c->drawTiles(receiver,tomb->parts,0x9e);
}

/* 0x00555E20 */
void PreviewDrawTiles1b5(const PreviewBindings *c,void *receiver)
{
    const LargeRoyalTombObject *const tomb=receiver;
    c->drawTiles(receiver,tomb->parts,0x1b5);
}

/* 0x0054F410 */
void PreviewDrawTiles201(const PreviewBindings *c,void *receiver)
{
    const GrandRoyalTombObject *const tomb=receiver;
    c->drawTiles(receiver,tomb->parts,0x201);
}

/* 0x00545F80 */
void *PreviewConstruct(const PreviewBindings *c,void *receiver)
{
    c->constructBase(receiver);
    uint32_t vtable = (uint32_t)c->vtable;
    memcpy(receiver,&vtable,sizeof(vtable));
    return receiver;
}

/* 0x004CDF80 */
uintptr_t StaticConstructObjectA(const ObjectStaticBindings *c)
{
    return c->constructA(c->objectA);
}

/* 0x0053DA60 */
void *StaticConstructSpriteObject(const ObjectStaticBindings *c)
{
    return c->constructSprite(c->spriteObject);
}
