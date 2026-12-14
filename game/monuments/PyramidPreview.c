#include "map/TerrainFlags.h"
#include "monuments/PyramidPreview.h"
#include <stddef.h>

_Static_assert(offsetof(PyramidTilePlacement,terminalTile)==24,
    "native EAAE9C placement result");

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

/* Reuse of complete old mixed Unit02086 with genuine clean C children. */
uint8_t PyramidPreviewIsAllowed(const PyramidPreviewContext *c,
    uint32_t center,int32_t tool,uint32_t *failureFlags)
{
    MapSurfaceContext *const surface=c->surface;
    const int32_t samples=*surface->previewCount;
    const int32_t half=*surface->orientation/2;
    uint8_t valid=1;
    *failureFlags=0;
    uint32_t style=*surface->pyramidStyle;
    for(int32_t row=0;;++row){
        const int32_t count=SignedBits(style==5?
            c->styleFivePieceCounts[tool]:c->pieceCounts[tool]);
        if(row>=count) break;
        uint32_t cell;
        if(style==5) cell=(uint32_t)c->styleFivePieceXy[row][1]*228u+
            (uint32_t)c->styleFivePieceXy[row][0];
        else cell=(uint32_t)c->pieceOffsets[row];
        cell+=center;
        for(int32_t n=0;n<samples;++n){
            const int32_t linear=SignedBits(cell);
            if(MapGridSizeReachesOutside(surface->geometry,
                linear%228,linear/228,3)) return 0;
            const uint32_t index=(uint32_t)n+(uint32_t)half*36u;
            const uint32_t tile=cell+(uint32_t)c->sampleOffsets[index];
            if(surface->map->terrain[tile]&TerrainMaskMonumentBlocked){
                valid=0;*failureFlags|=1u;
            }
        }
        if(samples>0) style=*surface->pyramidStyle;
    }
    if(PyramidHasComplexTemple(SignedBits(*surface->pyramidStyle),
        surface->pyramidComplexOffsets,tool)){
        const int32_t relative=SignedBits(
            (uint32_t)surface->pyramidComplexOffsets[tool]+center-
            (uint32_t)surface->map->origin);
        PyramidMapSegmentUpdate(surface,relative%228,relative/228,0,0);
        if(surface->pyramidPlacement->terminalTile==0){
            valid=0;*failureFlags|=2u;
        }
    }
    style=*surface->pyramidStyle;
    const int32_t count=SignedBits(style==5?
        c->styleFiveStripCounts[tool]:c->stripCounts[tool]);
    uint32_t tile=center+(uint32_t)(style==5?
        c->styleFiveStripOffsets[tool]:c->stripOffsets[tool]);
    for(int32_t n=0;n<count;++n,++tile){
        if(surface->map->terrain[tile]&(TerrainMaskMonumentBlocked&~(uint32_t)TerrainFlagRoad)){
            valid=0;*failureFlags|=4u;
        }
    }
    return valid;
}

uint8_t PyramidPreviewTryTile(const PyramidPreviewContext *c,
    uint32_t tile)
{
    uint32_t failureFlags;
    if(PyramidPreviewIsAllowed(c,tile,*c->tool,&failureFlags)==0)
        return 1;
    const int32_t relative=SignedBits(tile-(uint32_t)c->surface->map->origin);
    *c->anchorTile=tile;
    *c->anchorX=relative%228;
    *c->anchorY=relative/228;
    return 0;
}

static uint32_t Visit(uint32_t tile,int32_t x,int32_t y,void *context)
{
    /* Native callback ignores both coordinates and its physical fourth arg.
       Only AL is consumed by all four ring call sites. */
    (void)x;(void)y;
    return PyramidPreviewTryTile(context,tile);
}

void PyramidPreviewFindPlace(const PyramidPreviewContext *c)
{
    const int32_t tool=*c->tool;
    const int32_t radius=c->radiusByTool[tool];
    MapVisitDiamondRings(c->surface->geometry,
        SignedBits(*c->selectedTile),radius,Visit,(void *)c);
}
