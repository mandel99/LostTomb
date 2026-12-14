#include "runtime/PlacementConstructLive.h"
#include "runtime/GraphicsStartup.h"
#include "runtime/PlatformMeasureSpeed.h"

/* 0x004E50F0: first five words, then interleaved pairs. */
static void RecordConstruct(void *context, void *element)
{
    ProjectionRecord *r=element;
    (void)context;
    r->mapX=0; r->mapY=0; r->preservedWord2=0;
    r->preservedWord3=0; r->mapTileOffset=0;
    r->differenceStep=0; r->sumScale=0;
    r->sumStep=0; r->reverseDifferenceScale=0;
    r->reverseDifferenceStep=0; r->reverseSumScale=0;
    r->reverseSumStep=0; r->differenceScale=0;
}
static void RecordDestroy(void *context, void *element)
{
    (void)context; (void)element;
    ActorWalkingNoOperation();
}
static void SeedTemporary(ProjectionRecord *r, const uint32_t *tail)
{
    r->mapTileOffset=tail[0]; r->differenceStep=tail[1];
    r->sumStep=tail[2]; r->reverseDifferenceStep=tail[3];
    r->reverseSumStep=tail[4]; r->sumScale=tail[5];
    r->reverseDifferenceScale=tail[6]; r->reverseSumScale=tail[7];
    r->differenceScale=tail[8];
}
static void MakeRect(ProjectionRecord *r,int32_t x,int32_t y,
                      int32_t a,int32_t b)
{
    GraphicsWindowRect rect;
    (void)GraphicsWindowRectInitialize(&rect,x,y,a,b);
    r->mapX=(uint32_t)rect.left; r->mapY=(uint32_t)rect.top;
    r->preservedWord2=(uint32_t)rect.right;
    r->preservedWord3=(uint32_t)rect.bottom;
}
PlacementBaseLive *PlacementBaseConstructLive(
    const PlacementConstructLive *c, PlacementBaseLive *object)
{
    ProjectionRecord temp;
    CrtEhvecCtor(c->vector,&object->projection,0x34,1,
                           RecordConstruct,RecordDestroy,0);
    object->vtableWord=c->baseVtable;
    SeedTemporary(&temp,c->baseStackTail);
    MakeRect(&temp,0,0,1,7);
    ProjectionRecordCopy(&object->projection,&temp);
    RecordDestroy(0,&temp);
    for (unsigned i=0;i<3;i++) object->names[i]=c->baseNames[i];
    object->projectionCount=1; object->native08=0;
    return object;
}
typedef struct HouseFrame {
    const PlacementConstructLive *c;
    PlacementHousesLive *object;
    int32_t stage;
    ProjectionRecord temp;
} HouseFrame;
static void HouseBody(void *frame)
{
    HouseFrame *f=frame;
    const PlacementConstructLive *c=f->c;
    PlacementHousesLive *o=f->object;
    (void)PlacementBaseConstructLive(c,&o->base);
    f->stage=0;
    CrtEhvecCtor(c->vector,o->projection,0x34,2,
                          RecordConstruct,RecordDestroy,0);
    f->stage=1;
    o->base.vtableWord=c->houseVtable;
    for(unsigned i=0;i<10;i++) o->names[i]=c->houseNames[i];
    SeedTemporary(&f->temp,c->houseStackTail);
    MakeRect(&f->temp,0,0,6,0);
    f->stage=2;
    ProjectionRecordCopy(&o->projection[0],&f->temp);
    f->stage=1;
    RecordDestroy(0,&f->temp);
    MakeRect(&f->temp,2,6,1,1);
    f->stage=3;
    ProjectionRecordCopy(&o->projection[1],&f->temp);
    f->stage=1;
    RecordDestroy(0,&f->temp);
    o->base.projectionCount=3;
}
static void HouseCleanup(void *frame)
{
    HouseFrame *f=frame;
    /* 0x56B6EE/6F6 -> no-op temp destructor; 0x56B6D8 -> array;
       0x56B6D0 -> base destructor. Stage 2/3 both unwind to 1. */
    if(f->stage>=2) RecordDestroy(0,&f->temp);
    if(f->stage>=1) {
        f->stage=0;
        CrtEhvecDtor(f->c->vector,f->object->projection,0x34,2,
                              RecordDestroy,0);
    }
    if(f->stage>=0) {
        f->stage=-1;
        f->object->base.vtableWord=f->c->baseVtable;
        CrtEhvecDtor(f->c->vector,&f->object->base.projection,0x34,1,
                              RecordDestroy,0);
    }
}
PlacementHousesLive *PlacementHousesConstructLive(
    const PlacementConstructLive *c, PlacementHousesLive *object)
{
    HouseFrame f;
    f.c=c; f.object=object; f.stage=-1;
    c->guard->run(c->guard->userData,HouseBody,HouseCleanup,&f);
    return object;
}
