#include "map/TerrainFlags.h"
#include "editor/PaintApplyLive.h"
#include "building/BuildingTypeIds.h"
#include "editor/EditorToolIds.h"
static uint8_t SizeCheck(const PaintApplyLive *c,int32_t x,int32_t y)
{
    return c->ops->gridSizeCheck(c->ops->userData,*c->originX+x,*c->originY+y,4);
}
static void SaveXy(int16_t *xy,int32_t x,int32_t y)
{ xy[0]=(int16_t)x; xy[1]=(int16_t)y; }
static void PaintTile(const PaintApplyLive *c,int32_t tool,int32_t x,int32_t y)
{
    const PaintOperations *o=c->ops; void *u=o->userData;
    switch (tool) {
    case EditorToolClear:o->clearTile(u,x,y);break;
    case EditorToolTrees:o->setTrees(u,x,y);break;
    case EditorToolWater:o->setWater(u,x,y);break;
    case EditorToolRock:o->setRock(u,x,y,TerrainFlagRock);break;
    case EditorToolMonumentRock:o->setRock(u,x,y,TerrainMaskMonumentRock);break;
    case EditorToolOreRock:o->setRock(u,x,y,TerrainMaskOreRock);break;
    case EditorToolSecondOreRock:o->setRock(u,x,y,TerrainMaskSecondOreRock);break;
    case EditorToolThirdOreRock:o->setRock(u,x,y,TerrainMaskThirdOreRock);break;
    case EditorToolDune:o->setDune(u,x,y);break;
    case EditorToolMeadow:o->setMeadow(u,x,y);break;
    case EditorToolMarsh:o->setMarsh(u,x,y);break;
    case EditorToolFloodplain:o->setFloodplain(u,x,y);break;
    case Irrigation:o->setCanal(u,x,y);break;
    case EditorToolRoad:o->setRoad(u,x,y);break;
    case EditorToolRaiseLand:EditorElevationRaiseTile(c->refresh,x,y);break;
    case EditorToolLowerLand:EditorElevationLowerTile(c->refresh,x,y);break;
    /* 0x78 and 0x81 call the verified empty 0051F780. */
    default:break;
    }
}
static void RefreshTiles(const PaintApplyLive *c,int32_t tool,int32_t x,int32_t y,int32_t r)
{
    EditorTerrainContext *p=c->refresh;
    const int32_t x0=x-r,y0=y-r,x1=x+r,y1=y+r;
    switch(tool) {
    case EditorToolClear:EditorRefreshClear(p,x0,y0,x1,y1);break;
    case EditorToolTrees:EditorRefreshTrees(p,x0,y0,x1,y1);break;
    case EditorToolWater:EditorRefreshWater(p,x0,y0,x1,y1);break;
    case EditorToolShrub:EditorRefreshShrub(p,x0,y0,x1,y1);break;
    case EditorToolRock:case EditorToolOreRock:case EditorToolSecondOreRock:case EditorToolThirdOreRock:case EditorToolMonumentRock:
        EditorRefreshRockKind(p,x0,y0,x1,y1);break;
    case EditorToolDune:EditorRefreshDune(p,x0,y0,x1,y1);break;
    case EditorToolMarsh:EditorRefreshMarsh(p,x0,y0,x1,y1);break;
    case EditorToolMeadow:
        c->ops->refreshFertility(c->ops->userData,x0-1,y0-1,x1+1,y1+1,1);
        EditorRefreshMeadow(p,x0-4,y0-4,x1+4,y1+4);break;
    case EditorToolFloodplain:EditorRefreshFloodplain(p,x0,y0,x1,y1);break;
    case Irrigation:EditorRefreshCanal(p,x0,y0,x1,y1);break;
    case EditorToolRoad:EditorRefreshRoad(p,x0,y0,x1,y1);break;
    case EditorToolRaiseLand:case EditorToolLowerLand:case EditorToolAccessRamp:EditorRefreshElevation(p,x0,y0,x1,y1);break;
    default:break;
    }
}
/* 0x00478440 */
void EditorPaintApplyLive(const PaintApplyLive *c,int32_t x,int32_t y)
{
    const PaintOperations *o=c->ops; void *u=o->userData;
    *c->selectedTile=*c->gridOrigin+y*228+x;
    uint32_t masked=c->terrain[*c->selectedTile]&(TerrainMaskNotClear&~(uint32_t)TerrainFlagRoad);
    int32_t tool=*c->tool,idx;
    switch(tool) {
    case EditorToolEarthquakePoint:
        if (!masked) { c->earthquakeXy[1]=(int16_t)y;c->earthquakeXy[0]=(int16_t)x; } return;
    case EditorToolEntryPoint:case EditorToolExitPoint:
        if (!masked && SizeCheck(c,x,y)) {
            int16_t *p=tool==EditorToolEntryPoint?c->entryXy:c->exitXy;
            p[1]=(int16_t)y;p[0]=(int16_t)x;
        } return;
    case EditorToolInvasionPoint:
        if ((*c->invasionIndex<=8?masked==0:(masked&TerrainFlagWater)!=0) && SizeCheck(c,x,y)) {
            idx=*c->invasionIndex;c->invasionX[idx]=(int16_t)x;c->invasionY[idx]=(int16_t)y;
        } return;
    case EditorToolFishingPoint:
        if (masked&TerrainFlagWater) { idx=*c->fishingIndex;c->fishingX[idx]=(int16_t)x;c->fishingY[idx]=(int16_t)y; } return;
    case EditorToolHerdPoint:case EditorToolPredatorPoint:
        if ((uint8_t)o->terrainAllowed(u,c->terrain[*c->herdTile],(int8_t)(tool==EditorToolPredatorPoint))) {
            idx=*c->herdIndex;
            if(tool==EditorToolHerdPoint){c->herdX[idx]=(int16_t)x;c->herdY[idx]=(int16_t)y;}
            else {c->wideHerdX[idx]=x;c->wideHerdY[idx]=y;}
        } return;
    case EditorToolLandingPoint:
        if ((masked&TerrainFlagWater) && o->waterEdge(u,x,y)) {
            idx=*c->landingIndex;c->landingX[idx]=x;c->landingY[idx]=y;
        } return;
    case EditorToolRiverEntry:case EditorToolRiverExit:
        if (SizeCheck(c,x,y) && o->waterCorner(u,*c->selectedTile)) {
            if (tool==EditorToolRiverEntry) {
                SaveXy(c->riverEntryXy,x,y);o->setRiverEntry(u,(int16_t)x,(int16_t)y,1);
            } else {c->riverExitXy[1]=(int16_t)y;c->riverExitXy[0]=(int16_t)x;}
        } return;
    default:break;
    }
    int32_t brush=*c->brushSize;
    int32_t n=brush==0?1:brush==1?5:brush==2?13:brush==3?25:41;
    if (*c->toolKind==EditorActionRoad || tool==EditorToolAccessRamp) n=1;
    uint8_t changed=0;
    for (int32_t i=0;i<n;++i) {
        const int32_t px=x+c->offsets[i].x,py=y+c->offsets[i].y;
        if (px<0 || px>=*c->width || py<0 || py>=*c->height) continue;
        int32_t tile=*c->gridOrigin+228*py+px;
        int32_t building=c->buildingIds[tile];
        if (building) {
            o->clearBuildingTiles(u,building,px,py);
            o->deleteBuilding(u,building);
            tool=*c->tool;
        }
        uint32_t old=c->terrain[tile];
        PaintTile(c,tool,px,py);
        uint32_t next=c->terrain[tile];
        if(next&TerrainFlagFloodplain) changed|=o->extendFloodplain(u,px,py);
        else if(next&TerrainMaskFloodplainObstacle) changed|=o->removeBlocked(u,px,py);
        else if(!(next&TerrainFlagWater)) changed|=o->trimSpurs(u,px,py);
        /* Water branch calls 00477F60, which returns AL=0. */
        if ((old^c->terrain[tile])&(TerrainFlagWater|TerrainFlagFloodplain|TerrainFlagMarshland)) changed|=1;
        tool=*c->tool;brush=*c->brushSize;
    }
    if (changed) {
        if (!*c->immediateRevalidation) *c->pendingRevalidation=1;
        else {
            int32_t r=*c->difficulty==0?47:*c->difficulty==2?9:17;
            o->rebuildFertility(u,x-r,y-r,x+r,y+r);
            o->refreshRegion(u,x,y,r);
        }
        return;
    }
    int32_t r=brush==0?2:brush==1?3:brush==2?4:brush==3?5:6;
    if (*c->toolKind==EditorActionRoad) r=1;
    RefreshTiles(c,tool,x,y,r);
}
