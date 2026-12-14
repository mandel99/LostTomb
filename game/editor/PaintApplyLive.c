#include "editor/PaintApplyLive.h"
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
    case 0x74:o->clearTile(u,x,y);break;
    case 0x75:o->setTrees(u,x,y);break;
    case 0x76:o->setWater(u,x,y);break;
    case 0xa3:o->setRock(u,x,y,2);break;
    case 0xdf:o->setRock(u,x,y,0x20000002);break;
    case 0xa4:o->setRock(u,x,y,0x100002);break;
    case 0xa5:o->setRock(u,x,y,0x200002);break;
    case 0xa6:o->setRock(u,x,y,0x300002);break;
    case 0xc6:o->setDune(u,x,y);break;
    case 0x7a:o->setMeadow(u,x,y);break;
    case 0xc5:o->setMarsh(u,x,y);break;
    case 0x86:o->setFloodplain(u,x,y);break;
    case 0x87:o->setCanal(u,x,y);break;
    case 0x7d:o->setRoad(u,x,y);break;
    case 0x7b:EditorElevationRaiseTile(c->refresh,x,y);break;
    case 0x7c:EditorElevationLowerTile(c->refresh,x,y);break;
    /* 0x78 and 0x81 call the verified empty 0051F780. */
    default:break;
    }
}
static void RefreshTiles(const PaintApplyLive *c,int32_t tool,int32_t x,int32_t y,int32_t r)
{
    EditorTerrainContext *p=c->refresh;
    const int32_t x0=x-r,y0=y-r,x1=x+r,y1=y+r;
    switch(tool) {
    case 0x74:EditorRefreshClear(p,x0,y0,x1,y1);break;
    case 0x75:EditorRefreshTrees(p,x0,y0,x1,y1);break;
    case 0x76:EditorRefreshWater(p,x0,y0,x1,y1);break;
    case 0x78:EditorRefreshShrub(p,x0,y0,x1,y1);break;
    case 0xa3:case 0xa4:case 0xa5:case 0xa6:case 0xdf:
        EditorRefreshRockKind(p,x0,y0,x1,y1);break;
    case 0xc6:EditorRefreshDune(p,x0,y0,x1,y1);break;
    case 0xc5:EditorRefreshMarsh(p,x0,y0,x1,y1);break;
    case 0x7a:
        c->ops->refreshFertility(c->ops->userData,x0-1,y0-1,x1+1,y1+1,1);
        EditorRefreshMeadow(p,x0-4,y0-4,x1+4,y1+4);break;
    case 0x86:EditorRefreshFloodplain(p,x0,y0,x1,y1);break;
    case 0x87:EditorRefreshCanal(p,x0,y0,x1,y1);break;
    case 0x7d:EditorRefreshRoad(p,x0,y0,x1,y1);break;
    case 0x7b:case 0x7c:case 0x81:EditorRefreshElevation(p,x0,y0,x1,y1);break;
    default:break;
    }
}
/* 0x00478440 */
void EditorPaintApplyLive(const PaintApplyLive *c,int32_t x,int32_t y)
{
    const PaintOperations *o=c->ops; void *u=o->userData;
    *c->selectedTile=*c->gridOrigin+y*228+x;
    uint32_t masked=c->terrain[*c->selectedTile]&0xeefed73fu;
    int32_t tool=*c->tool,idx;
    switch(tool) {
    case 0x77:
        if (!masked) { c->entryXy[1]=(int16_t)y;c->entryXy[0]=(int16_t)x; } return;
    case 0x7f:case 0x80:
        if (!masked && SizeCheck(c,x,y)) {
            int16_t *p=tool==0x7f?c->exitXy:c->secondExitXy;
            p[1]=(int16_t)y;p[0]=(int16_t)x;
        } return;
    case 0x7e:
        if ((*c->invasionIndex<=8?masked==0:(masked&4)!=0) && SizeCheck(c,x,y)) {
            idx=*c->invasionIndex;c->invasionX[idx]=(int16_t)x;c->invasionY[idx]=(int16_t)y;
        } return;
    case 0x84:
        if (masked&4) { idx=*c->fishingIndex;c->fishingX[idx]=(int16_t)x;c->fishingY[idx]=(int16_t)y; } return;
    case 0x85:case 0x8b:
        if ((uint8_t)o->terrainAllowed(u,c->terrain[*c->herdTile],(int8_t)(tool==0x8b))) {
            idx=*c->herdIndex;
            if(tool==0x85){c->herdX[idx]=(int16_t)x;c->herdY[idx]=(int16_t)y;}
            else {c->wideHerdX[idx]=x;c->wideHerdY[idx]=y;}
        } return;
    case 0xd6:
        if ((masked&4) && o->waterEdge(u,x,y)) {
            idx=*c->landingIndex;c->landingX[idx]=x;c->landingY[idx]=y;
        } return;
    case 0x82:case 0x83:
        if (SizeCheck(c,x,y) && o->waterCorner(u,*c->selectedTile)) {
            if (tool==0x82) {
                SaveXy(c->riverEntryXy,x,y);o->setRiverEntry(u,(int16_t)x,(int16_t)y,1);
            } else {c->riverExitXy[1]=(int16_t)y;c->riverExitXy[0]=(int16_t)x;}
        } return;
    default:break;
    }
    int32_t brush=*c->brushSize;
    int32_t n=brush==0?1:brush==1?5:brush==2?13:brush==3?25:41;
    if (*c->toolKind==10 || tool==0x81) n=1;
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
        if(next&0x10000) changed|=o->extendFloodplain(u,px,py);
        else if(next&0x22341a33) changed|=o->removeBlocked(u,px,py);
        else if(!(next&4)) changed|=o->trimSpurs(u,px,py);
        /* Water branch calls 00477F60, which returns AL=0. */
        if ((old^c->terrain[tile])&0x50004) changed|=1;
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
    if (*c->toolKind==10) r=1;
    RefreshTiles(c,tool,x,y,r);
}
