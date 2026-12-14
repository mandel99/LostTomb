#include "monuments/TempleWorkerLive.h"
void PyramidTempleWorkerLive(const TempleWorkerLive *c,int32_t building,int32_t walker,uint8_t next){
    const BuildingTypeRecord *b=c->buildings+building;
    WalkerQueryRecord *w=c->walkers+walker;
    uint8_t variant=b->pyramidSizeVariant;
    if(!PyramidHasComplexTemple(*c->style,c->templeTypes,variant)){w->actionState=next;return;}
    int32_t cell=(int32_t)((uint32_t)c->templeOffsets[variant]+(uint32_t)b->gridOffset-(uint32_t)*c->gridOrigin);
    PyramidMapSegmentUpdate(c->surface,cell%228,cell/228,3,0);
    cell=*c->targetCell;
    if(!cell||cell!=w->destinationGridOffset){w->actionState=next;return;}
    w->waitTicks=(int16_t)((uint16_t)w->waitTicks+1u);
    if(w->waitTicks<200)return;
    cell=(int32_t)((uint32_t)cell-(uint32_t)*c->gridOrigin);
    int32_t x=cell%228,y=cell/228;
    int32_t id=BuildingAllocate(c->allocation,(uint32_t)*c->currentPlayer,(uint32_t)*c->targetKind,x,y,0,0);
    BuildingConstructionAddToMap(c->construction,(uint32_t)*c->currentPlayer,*c->targetKind,id,x,y,2,1,0);
    MapRefreshChannelRegion(c->surface,0,0,*c->mapWidth-1,*c->mapHeight-1,0);
    b=c->buildings+id;int32_t size=b->size;
    MapRoutingUpdateCitizenRect(c->routing,b->x-size,b->y-size,b->x+size,b->y+size,1);
    size=b->size;
    MapRoutingUpdateLandNoncitizenRect(c->routing,b->x-size,b->y-size,b->x+size,b->y+size);
    w->actionState=next;
    BuildingConstructionAddToMap(c->construction,(uint32_t)*c->currentPlayer,*c->targetKind,id,x,y,2,0,0);
}
