#include "rendering/TempleAnnexDraw.h"
#include "rendering/UpperSpriteDraw.h"
#include "building/BuildingStateIds.h"
#include <stddef.h>
#include "map/OrientationIds.h"
#include "religion/GodIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(sizeof(TempleAnnexPart)==16 &&
    offsetof(TempleAnnexPart,onRoad)==0 &&
    offsetof(TempleAnnexPart,size)==4 &&
    offsetof(TempleAnnexPart,dy)==8 &&
    offsetof(TempleAnnexPart,dx)==12,
    "native gatehouse part layout");

static int32_t AddI32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}

static void DrawTop(TempleAnnexDrawContext *c,int32_t image,
    int32_t x,int32_t y)
{
    const UpperSpriteDrawContext top={
        c->draw->images,c->draw->imagePixels,*c->draw->imageCount,
        c->draw->clip,c->draw->surfacePixels,c->draw->pitchBytes,
        *c->draw->tint,&c->draw->state->source.pixels};
    (void)ImageDrawIsometricTop(&top,image,x,y);
}

/* Complete typed C translation of Pharaoh.exe 0x004C0160. */
void TempleComplexDrawAnnex(TempleAnnexDrawContext *c,
    int32_t buildingId)
{
    const BuildingTypeRecord *const b=&c->buildings[buildingId];
    int32_t god=c->godWithStatus(c->userData,2);
    if(god<Osiris) {
        god=c->godWithStatus(c->userData,1);
        if(god<Osiris) god=Osiris;
    }
    const int32_t godGroup=c->godImageGroups[god];
    const int32_t direction=b->reservedAa[0];
    int32_t facing=AddI32(direction,c->mapOrientation);
    if(facing>7) facing-=8;
    int32_t xAdjust=64,yAdjust=-90,flip=0;
    switch(facing) {
    case WalkerDirectionTop:case WalkerDirectionBottomRight:case WalkerDirectionBottom:case WalkerDirectionTopLeft:
        xAdjust=-1;yAdjust=-65;flip=1;break;
    case WalkerDirectionTopRight:case WalkerDirectionRight:case WalkerDirectionBottomLeft:case WalkerDirectionLeft:
        xAdjust=12;yAdjust=-64;break;
    default:break;
    }
    for(int32_t slot=2;slot<=3;++slot) {
        const TempleAnnexPart *const part=
            &c->parts[c->orientationParts[facing*4+slot]];
        int32_t tileX=b->x,tileY=b->y;
        if(direction==WalkerDirectionTop) {
            tileX=AddI32(tileX,part->dx);
            tileY=AddI32(tileY,part->dy);
        } else if(direction==WalkerDirectionTopRight) {
            tileX=AddI32(tileX,part->dy);
            tileY=AddI32(tileY,part->dx);
        }
        int32_t image,shiftX=0,shiftY=0;
        if(slot==2) {
            image=AddI32(c->statueImageFirst,flip);
            shiftX=xAdjust;shiftY=yAdjust;
        } else {
            const int32_t delta=part->size-1;
            if(c->mapOrientation==OrientationRight) tileX=AddI32(tileX,delta);
            else if(c->mapOrientation==OrientationBottom) {
                tileX=AddI32(tileX,delta);tileY=AddI32(tileY,delta);
            } else if(c->mapOrientation!=OrientationTop) tileY=AddI32(tileY,delta);
            image=AddI32((int32_t)c->groups[godGroup].firstImage,flip);
        }
        int32_t pixelX=0,pixelY=0;
        c->projectTile(c->userData,tileX,tileY,&pixelX,&pixelY);
        pixelX=AddI32(pixelX,shiftX);pixelY=AddI32(pixelY,shiftY);
        if(b->state==BuildingStateDeletedByPlayer)*c->tint=UINT16_C(0xf863);
        (void)ImageDraw(c->draw,(uint32_t)image,
            (uint32_t)pixelX,(uint32_t)pixelY);
        DrawTop(c,image,pixelX,pixelY);
        *c->tint=0;
    }
}
