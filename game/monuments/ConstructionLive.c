#include "monuments/ConstructionLive.h"
#include <stddef.h>
#include "building/BuildingTypeIds.h"
_Static_assert(sizeof(MonumentImagePart)==52,"part stride");
_Static_assert(offsetof(BuildingTypeRecord,sunTempleVariant)==0x54,"slot offset");
_Static_assert(offsetof(BuildingTypeRecord,royalTombProgress)==0x60,"progress offset");
static void PositionMain(MonumentConstructionLive *c,int32_t id,int32_t x,int32_t y,int32_t dx,int32_t dy){
    BuildingTypeRecord *b=&c->buildings[id];
    b->x=(int16_t)((uint32_t)x+(uint32_t)dx); b->y=(int16_t)((uint32_t)y+(uint32_t)dy);
    b->gridOffset=(int32_t)((uint32_t)*c->mapOrigin+228u*((uint32_t)y+(uint32_t)dy)+(uint32_t)x+(uint32_t)dx);
}
static void ClearProgress(BuildingTypeRecord *b,int32_t slot,int32_t primary){
    b->sunTempleVariant=slot;b->monumentStage=0;b->royalTombProgress=primary;b->monumentWorkerId=0;
}
void SunTempleConstructLive(MonumentConstructionLive *c,int32_t x,int32_t y,int32_t id){
    int32_t slot=ConstructionMonumentRegister(c->support,id);
    PositionMain(c,id,x,y,c->sunParts[0].dx,c->sunParts[0].dy);
    BuildingTypeRecord *b=&c->buildings[id]; b->subtype=0;b->size=(uint8_t)c->sunParts[0].size;b->prevPartBuildingId=0;ClearProgress(b,slot,1);
    SunTempleUpdateMap(c->image,id);MapBuildingUndoCapture(c->undo,id);
    for(int32_t i=1;i<=99;i++){
        const MonumentImagePart *p=&c->sunParts[i];
        int32_t child=BuildingAllocate(c->allocation,*c->player,SunTemple,(int32_t)((uint32_t)x+(uint32_t)p->dx),(int32_t)((uint32_t)y+(uint32_t)p->dy),0,id+1);
        b=&c->buildings[child];b->prevPartBuildingId=(int16_t)id;c->buildings[id].nextPartBuildingId=(int16_t)child;
        b->nextPartBuildingId=0;b->subtype=(int16_t)i;b->size=(uint8_t)p->size;ClearProgress(b,slot,0);
        SunTempleUpdateMap(c->image,child);MapBuildingUndoCapture(c->undo,child);id=child;
    }
}
void LighthouseConstructLive(MonumentConstructionLive *c,LighthouseConstructionReceiver *r,int32_t x,int32_t y,int32_t id,uint8_t skipRegister){
    int32_t slot=0;if(!skipRegister)slot=ConstructionMonumentRegister(c->support,id);
    PositionMain(c,id,x,y,*r->primaryDx,*r->primaryDy);
    BuildingTypeRecord *b=&c->buildings[id];b->subtype=0;b->size=(uint8_t)*r->primarySize;b->prevPartBuildingId=0;ClearProgress(b,slot,1);
    MapBuildingUndoCapture(c->undo,id);r->updateMap(r->userData,id);
    int32_t child=BuildingAllocate(c->allocation,*c->player,Lighthouse,(int32_t)((uint32_t)x+(uint32_t)*r->secondaryDx),(int32_t)((uint32_t)y+(uint32_t)*r->secondaryDy),0,id+1);
    b=&c->buildings[child];b->prevPartBuildingId=(int16_t)id;c->buildings[id].nextPartBuildingId=(int16_t)child;b->nextPartBuildingId=0;
    b->subtype=(int16_t)*r->secondarySubtype;b->size=(uint8_t)*r->secondarySize;ClearProgress(b,slot,0);
    MapBuildingUndoCapture(c->undo,child);r->updateMap(r->userData,child);*r->state=0;MapRefreshAllTiles(c->surface);
}
