#include "ui/CityMapInput.h"
#include "building/BuildingTypeIds.h"

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

void PyramidPreviewUpdate(const CityMapInputContext *c)
{
    if(*c->constructionTool==Pyramid)
        PyramidPreviewFindPlace(c->preview);
}

/* Complete old mixed Unit00048 algorithm; all children now actual typed C. */
void CityViewMouseSelect(const CityMapInputContext *c)
{
    const PyramidPreviewContext *const preview=c->preview;
    *c->mapY=0;*c->mapX=0;
    const uint32_t cell=(uint32_t)CityViewMouseToGridOffset(c->view,
        c->projection,c->hit,*c->mouseX,*c->mouseY);
    *preview->selectedTile=cell;
    if(cell==0) return;
    const int32_t relative=SignedBits(cell-(uint32_t)preview->surface->map->origin);
    const int32_t x=relative%228,y=relative/228;
    *c->mapX=x;
    const uint8_t locked=*c->selectionLocked;
    *c->mapY=y;
    if(locked!=0) return;
    *preview->anchorTile=cell;*preview->anchorX=x;*preview->anchorY=y;
    PyramidPreviewUpdate(c);
}
