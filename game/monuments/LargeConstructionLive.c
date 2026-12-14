#include "monuments/LargeConstructionLive.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
_Static_assert(sizeof(BuildingRecord)==0x108,"building stride");
_Static_assert(offsetof(BuildingRecord,royalTombView)==0x90,"view offset");
_Static_assert(offsetof(BuildingRecord,royalTombClosedImage)==0x9c,"image offset");
_Static_assert(offsetof(BuildingRecord,complexProgressFlags)==0x64,"flags offset");
_Static_assert(offsetof(BuildingRecord,royalTombNeighbourOffsets)==0x6c,"neighbour offsets");
_Static_assert(offsetof(BuildingRecord,royalTombRemainingWork)==0x84,"remaining work");
static void CopyPartWords(BuildingRecord *b,const RoyalTombArrays *a,uint32_t i){
    for(unsigned j=0;j<6;++j)b->royalTombNeighbourOffsets[j]=a->neighbourOffsets[i][j];
    for(unsigned j=0;j<3;++j)b->royalTombRemainingWork[j]=a->remainingWork[i][j];
}
static void InitializeProgress(BuildingRecord *b,int32_t slot,int32_t primary){
    b->sunTempleVariant=slot;b->monumentStage=0;b->royalTombProgress=primary;b->monumentWorkerId=0;
}
/* Projection record words 0..3 of a part: tile x, tile y, size and part index. */
static int16_t PartIndex(const ProjectionRecord *p){return (int16_t)(uint16_t)p->preservedWord3;}
static uint8_t PartSize(const ProjectionRecord *p){return (uint8_t)p->preservedWord2;}
static void ConstructParts(LargeConstructionContext *c,const RoyalTombArrays *a,int32_t x,int32_t y,int32_t id,uint8_t skip,uint32_t kind){
    int32_t slot=0;
    if(!skip)slot=ConstructionMonumentRegister(c->support,id);
    const ProjectionRecord *p=&a->parts[0];
    uint32_t dx=p->mapX,dy=p->mapY;
    a->head->materialRequest=0;a->head->idle=1;
    BuildingRecord *b=&c->buildings[id];
    b->x=(int16_t)((uint32_t)x+dx);b->y=(int16_t)((uint32_t)y+dy);
    b->gridOffset=(int32_t)((uint32_t)*c->mapOrigin+228u*((uint32_t)y+dy)+dx+(uint32_t)x);
    b->subtype=PartIndex(p);b->size=PartSize(p);b->prevPartBuildingId=0;
    InitializeProgress(b,slot,1);
    /* The small and grand variants store flags before the closed image. */
    if(kind==SmallRoyalTomb||kind==GrandRoyalTomb)b->complexProgressFlags=1;
    b->royalTombClosedImage=a->closedImage[0];
    if(kind!=SmallRoyalTomb&&kind!=GrandRoyalTomb)b->complexProgressFlags=1;
    b->royalTombView=a->view[0];b->royalTombChamberKind=a->chamberKind[0];
    b->royalTombCompletedImage=a->completedImage[0];b->royalTombStock=0;
    CopyPartWords(b,a,0);
    MapBuildingUndoCapture(c->undo,id);
    a->head->header.pending=0;
    int32_t prev=id;
    /* The primary plus count-1 children make count parts; the native then
       updates count consecutive IDs starting at the primary. */
    for(uint32_t i=1;i<a->partCount;++i){
        const ProjectionRecord *g=&a->parts[i];
        int32_t child=BuildingAllocate(c->allocation,*c->player,kind,
            (int32_t)((uint32_t)x+g->mapX),(int32_t)((uint32_t)y+g->mapY),0,(int32_t)((uint32_t)prev+1));
        b=&c->buildings[child];b->prevPartBuildingId=(int16_t)prev;
        c->buildings[prev].nextPartBuildingId=(int16_t)child;b->nextPartBuildingId=0;
        b->subtype=PartIndex(g);b->size=PartSize(g);InitializeProgress(b,slot,0);
        if(kind==MediumRoyalTomb)b->royalTombClosedImage=a->closedImage[i];
        b->royalTombView=a->view[i];b->complexProgressFlags=0;
        if(kind==GrandRoyalTomb)b->royalTombClosedImage=a->closedImage[i];
        b->royalTombChamberKind=a->chamberKind[i];
        if(kind==LargeRoyalTomb)b->royalTombClosedImage=a->closedImage[i];
        b->royalTombCompletedImage=a->completedImage[i];b->royalTombStock=0;
        if(kind==SmallRoyalTomb)b->royalTombClosedImage=a->closedImage[i];
        CopyPartWords(b,a,i);
        MapBuildingUndoCapture(c->undo,child);prev=child;
    }
    for(uint32_t i=0;i<a->partCount;++i)c->updateMap(c->user,a->head,(int32_t)((uint32_t)id+i));
    MapRefreshAllTiles(c->surface);
}
/* One entry per royal tomb size; the part count comes from the object layout. */
void MonumentConstructSmallRoyalTomb(LargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const RoyalTombArrays a=ROYAL_TOMB_ARRAYS((SmallRoyalTombObject *)r);ConstructParts(c,&a,x,y,id,skip,SmallRoyalTomb);
}
void MonumentConstructGrandRoyalTomb(LargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const RoyalTombArrays a=ROYAL_TOMB_ARRAYS((GrandRoyalTombObject *)r);ConstructParts(c,&a,x,y,id,skip,GrandRoyalTomb);
}
void MonumentConstructLargeRoyalTomb(LargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const RoyalTombArrays a=ROYAL_TOMB_ARRAYS((LargeRoyalTombObject *)r);ConstructParts(c,&a,x,y,id,skip,LargeRoyalTomb);
}
void MonumentConstructMediumRoyalTomb(LargeConstructionContext *c,void *r,int32_t x,int32_t y,int32_t id,uint8_t skip){
    const RoyalTombArrays a=ROYAL_TOMB_ARRAYS((MediumRoyalTombObject *)r);ConstructParts(c,&a,x,y,id,skip,MediumRoyalTomb);
}
