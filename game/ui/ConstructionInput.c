#include "ui/ConstructionInput.h"
#include "building/FerryLinkIds.h"
#include "ui/WindowIds.h"
#include "building/BuildMenuIds.h"
#include "building/BuildingTypeIds.h"

void ConstructionBegin(const ConstructionInputContext *c)
{
    if(*c->anchorTile==0 || *c->inputLocked!=0) return;
    const int32_t y=*c->anchorY,x=*c->anchorX;
    *c->endY=y;*c->startY=y;*c->endX=x;*c->startX=x;
    *c->byte605798=0;
    const uint32_t tile=(uint32_t)*c->mapOrigin+(uint32_t)y*228u+(uint32_t)x;
    *c->firstTile=tile;
    const uint32_t value=c->bytesAb623c[tile];
    const int32_t ferry=*c->ferryState;
    *c->initialCellByte=value;
    if((ferry!=0 || *c->tool!=FerryLanding) && ConstructionBackupMap(c->undo)==0)
        return;
    const int32_t mode=*c->tool;
    *c->dragStarted=1;
    if(mode==Road) (void)MapConstructionDistances(c->routes,*c->endX,*c->endY,0);
    if(*c->tool==MudWall) (void)MapConstructionWallDistances(c->routes,*c->endX,*c->endY);
    if(*c->tool==BrickWall) (void)MapConstructionWallDistances(c->routes,*c->endX,*c->endY);
    if(*c->tool==Wall) (void)MapConstructionWallDistances(c->routes,*c->endX,*c->endY);
    if(*c->tool==IrrigationDitch) (void)MapConstructionDistances(c->routes,*c->endX,*c->endY,1);
    if(*c->tool==WaterLiftTool) (void)MapConstructionDistances(c->routes,*c->endX,*c->endY,1);
}

uint32_t ConstructionCancelLive(const ConstructionInputContext *c)
{
    uint32_t changed=*c->currentWindow!=WindowCity;
    if(*c->tool!=BuildingNone) changed=1;
    const int32_t ferry=*c->ferryState;
    *c->currentWindow=WindowCity;*c->tool=BuildingNone;*c->dragStarted=0;
    *c->startX=0;*c->endX=0;*c->startY=0;*c->endY=0;
    if(ferry==FerryLinkFirstPlaced)
        ConstructionFerryCancel(c->ferryState,c->buildings,*c->ferryFirstBuilding);
    if(*c->ferryState==FerryLinkExistingFirst) *c->ferryState=FerryLinkNone;
    *c->redraw=1;
    return changed;
}
