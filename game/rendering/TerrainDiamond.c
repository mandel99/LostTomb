#include "rendering/TerrainDiamond.h"
#include <string.h>

/* Reused TerrainDiamond C: packed rows2,6,...,58,58,...,6,2. Edge paths
 * crop30 pixels from the left or retain28 at the right. */
static void Diamond(const TerrainRasterTarget *target,
    const uint8_t *source,int32_t verticalClip,int32_t side,int32_t masked)
{
    const uint32_t offset=(uint32_t)target->x*2u+
        (uint32_t)target->y*(uint32_t)target->pitchBytes;
    uint8_t *const destination=target->surfacePixels+(int32_t)offset;
    uint32_t outputRow=0;
    for(uint32_t row=0;row<30;++row) {
        const uint32_t half=row<15?row:29u-row;
        const uint32_t width=half*4u+2u,left=(58u-width)/2u;
        uint32_t start=left,end=left+width;
        if(verticalClip==3 && row<15) {source+=width*2u;continue;}
        if(verticalClip==4 && row>=15)break;
        if(side==1 && start<30)start=30;
        if(side==2 && end>28)end=28;
        for(uint32_t column=start;column<end;++column) {
            uint16_t value;
            const uint32_t x=column-(side==1?30u:0u);
            uint32_t sourceColumn=column-left;
            /* Possible original raster bugs: the left edge repeats one DWORD
             * on row15 and retains an earlier high EAX WORD on row25.
             * Preserve the native visible pixels in both masked variants. */
            if(side==1 && ((row==15 && (column==38 || column==39)) ||
                (row==25 && column==37)))sourceColumn-=2;
            memcpy(&value,source+sourceColumn*2u,2);
            if(masked)value&=target->tint;
            memcpy(destination+outputRow*(uint32_t)target->pitchBytes+x*2u,&value,2);
        }
        source+=width*2u;
        ++outputRow;
    }
}

void TerrainDiamondMask(const TerrainRasterTarget *target,
    const uint8_t *pixels,int32_t clip) {Diamond(target,pixels,clip,0,1);}
void TerrainDiamondDraw(const TerrainRasterTarget *target,
    const uint8_t *pixels,int32_t clip)
{
    if(target->tint!=0)TerrainDiamondMask(target,pixels,clip);
    else Diamond(target,pixels,clip,0,0);
}
void TerrainDiamondMaskLeft(const TerrainRasterTarget *target,
    const uint8_t *pixels,int32_t clip) {Diamond(target,pixels,clip,1,1);}
void TerrainDiamondDrawLeft(const TerrainRasterTarget *target,
    const uint8_t *pixels,int32_t clip)
{
    if(target->tint!=0)TerrainDiamondMaskLeft(target,pixels,clip);
    else Diamond(target,pixels,clip,1,0);
}
void TerrainDiamondMaskRight(const TerrainRasterTarget *target,
    const uint8_t *pixels,int32_t clip) {Diamond(target,pixels,clip,2,1);}
void TerrainDiamondDrawRight(const TerrainRasterTarget *target,
    const uint8_t *pixels,int32_t clip)
{
    if(target->tint!=0)TerrainDiamondMaskRight(target,pixels,clip);
    else Diamond(target,pixels,clip,2,0);
}

static int32_t Footprint(TerrainFootprintContext *context,uint32_t size)
{
    SpriteClipState *const clip=context->clip;
    const uint32_t x=(uint32_t)clip->drawX,y=(uint32_t)clip->drawY;
    uint32_t tile=0;
    clip->imageWidth=58;
    clip->imageHeight=30;
    for(uint32_t diagonal=0;diagonal<2u*size-1u;++diagonal) {
        const uint32_t count=diagonal<size?diagonal+1u:2u*size-1u-diagonal;
        const uint32_t left=x-(count-1u)*30u;
        for(uint32_t column=0;column<count;++column,++tile) {
            clip->drawX=(int32_t)(left+column*60u);
            clip->drawY=(int32_t)(y+diagonal*15u);
            GraphicsClipSpriteHorizontal(clip);
            GraphicsClipSpriteVertical(clip);
            if(clip->verticalClip==5)continue;
            const uint8_t *const pixels=context->pixels+tile*1800u;
            const TerrainRasterTarget target={context->surfacePixels,
                context->pitchBytes,clip->drawX,clip->drawY,context->tint};
            if(clip->horizontalClip==1)
                TerrainDiamondDrawLeft(&target,pixels,clip->verticalClip);
            else if(clip->horizontalClip==2)
                TerrainDiamondDrawRight(&target,pixels,clip->verticalClip);
            else TerrainDiamondDraw(&target,pixels,clip->verticalClip);
        }
    }
    return 58;
}

int32_t TerrainFootprintDraw2(TerrainFootprintContext *c) {return Footprint(c,2);}
int32_t TerrainFootprintDraw3(TerrainFootprintContext *c) {return Footprint(c,3);}
int32_t TerrainFootprintDraw4(TerrainFootprintContext *c) {return Footprint(c,4);}
int32_t TerrainFootprintDraw5(TerrainFootprintContext *c) {return Footprint(c,5);}
int32_t TerrainFootprintDraw6(TerrainFootprintContext *c) {return Footprint(c,6);}
