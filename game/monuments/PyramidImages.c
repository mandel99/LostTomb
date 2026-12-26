#include "assets/ImageGroups.h"
#include "map/TerrainFlags.h"
#include "monuments/PyramidImages.h"
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(PyramidImageShape)==8 &&
    offsetof(PyramidImageShape,native04)==4 &&
    sizeof(PyramidWorkerOffset)==8 &&
    offsetof(PyramidWorkerOffset,y)==4,
    "qualified template/worker table views");
_Static_assert(offsetof(BuildingRecord,pyramidWorkerXA)==0x5c &&
    offsetof(BuildingRecord,pyramidWorkerXB)==0x60 &&
    offsetof(BuildingRecord,pyramidWorkerImage)==0x68 &&
    offsetof(BuildingRecord,pyramidTransientImage)==0x6c,
    "native pyramid rendering fields");

typedef struct StyleThreeOverride {
    uint8_t slot;
    int16_t x,y;
} StyleThreeOverride;

/* Native 005F57C8 has a second coordinate pair for main pyramid parts.
 * Most pairs equal the first; these are its fourteen differing records. */
static const StyleThreeOverride styleThreeMainOverrides[]={
    {6,-69,-23},{7,-49,-37},{8,-29,-52},{9,-7,-68},
    {10,13,-82},{11,32,-97},{31,-20,-22},{32,-14,-37},
    {34,12,-83},{35,18,-98},{37,23,-26},{38,21,-42},
    {40,-9,-86},{41,-11,-102}
};

void PyramidCoordinateTablesInit(
    PyramidCoordinateTableStorage *s,
    const PyramidImageData *d)
{
    /* Native 005F5BF8: x,y shift of a ramp part by shape. */
    static const int32_t rampPartOffsets[9*2]={
        0,0, 0,0, 0,0, 0,0, 0,0, -13,7, 13,7, 0,0, 0,0
    };
    static const int32_t heights[30]={
        0,90,0,0,0,0,0,90,135,180,0,0,0,90,180,225
    };
    memcpy(s->styleOneHeights,heights,sizeof(heights));
    for(int32_t shape=0;shape<9;++shape) {
        for(int32_t step=0;step<6;++step) {
            const int32_t slot=shape*6+step;
            const PyramidWorkerOffset *const regular=&d->worker[shape][step];
            const PyramidWorkerPoint *const style3=&d->workerStyle3[shape][step];
            s->regularOffsets[slot*2]=(int16_t)regular->x;
            s->regularOffsets[slot*2+1]=regular->y;
            s->styleThreeOffsets[slot*4]=(int16_t)style3->x;
            s->styleThreeOffsets[slot*4+1]=(int16_t)style3->y;
            s->styleThreeOffsets[slot*4+2]=(int16_t)style3->x;
            s->styleThreeOffsets[slot*4+3]=(int16_t)style3->y;
        }
    }
    memcpy(s->mainPartOffsets,rampPartOffsets,sizeof(rampPartOffsets));
    for(size_t i=0;i<sizeof(styleThreeMainOverrides)/
            sizeof(styleThreeMainOverrides[0]);++i) {
        const StyleThreeOverride *const value=&styleThreeMainOverrides[i];
        s->styleThreeOffsets[value->slot*4+2]=value->x;
        s->styleThreeOffsets[value->slot*4+3]=value->y;
    }
    s->tables=(MonumentCoordinateTables){
        s->styleOneHeights,
        (const int32_t *)(const void *)&d->regular[0][0].shape,
        (const int32_t *)(const void *)&d->mastaba[0][0].shape,
        s->regularOffsets,s->styleThreeOffsets,s->mainPartOffsets};
}

static void WorkerOffset(const PyramidImageData *d,
    int16_t *x,int16_t *y,uint32_t position,uint32_t shape,uint32_t style)
{
    if(style==2){
        const uint32_t step=(position-1u)%6u>=3u?3u:0u;
        const PyramidWorkerPoint *const p=&d->workerStyle3[shape][step];
        *x=(int16_t)p->x;*y=(int16_t)p->y;
    }else{
        const uint32_t step=style==1?(position*2u-2u)%6u:(position-1u)%6u;
        const PyramidWorkerOffset *const p=&d->worker[shape][step];
        *x=(int16_t)(d->workerBase[shape].x+p->x);
        *y=(int16_t)((uint32_t)d->workerBase[shape].y+
            (style==1?(uint32_t)(p->y/2):(uint16_t)p->y));
    }
}

/* Reused whole Unit02091 C, native004EDF50. */
void PyramidUpdatePieceImage(PyramidImageContext *c,
    int32_t id,int32_t rotation,int32_t kind)
{
    MapSurfaceContext *const s=c->surface;
    BuildingRecord *const b=&s->buildings[id];
    b->pyramidTransientImage=0;
    if(b->pyramidWorkPhase>1){
        PyramidUpdateFinishedPiece(c,id,rotation,kind);return;
    }
    const uint32_t mode=*s->pyramidStyle;
    const int32_t piece=b->subtype;
    uint32_t shape=(uint32_t)(mode==5?c->data->mastaba[kind][piece].shape:
        c->data->regular[kind][piece].shape);
    if((int32_t)shape<4){shape+=(uint32_t)rotation;if((int32_t)shape>=4)shape-=4;}
    else if((int32_t)shape<8){shape+=(uint32_t)rotation;if((int32_t)shape>=8)shape-=4;}
    else if(shape==9)shape=9u+(uint32_t)rotation;
    const uint32_t base=s->groups[ImageGroupPyramidBricks].firstImage;
    const uint32_t workShape=mode==5?0:shape;
    uint32_t workImage=0,image=0;
    int groundOnly=0;
    if(mode!=5){
        if(shape==5)workImage=base+109;
        else if(shape==6)workImage=base+(mode==3?112u:110u);
        else if(mode==3){
            if(shape==1)workImage=base+115;
            else if(shape==2)workImage=base+119;
            else if(shape==3)workImage=base+123;
        }
    }
    const uint32_t step=b->pyramidWorkColumn,layer=b->pyramidWorkRow;
    if(b->pyramidWorkPhase==0 || mode==5){
        if(step==0){
            if(piece<4 && mode!=5)
                image=s->groups[ImageGroupPyramidCorner].firstImage+c->data->corners[rotation][piece];
            else groundOnly=1;
        }else if(layer<b->pyramidTargetLayers || shape==8)
            image=base+step+95u+(s->random[b->gridOffset]&1u)*6u;
        else if(mode==1)
            image=s->groups[c->data->roofLayers[(uint32_t)kind*6u+layer]?763:752].firstImage+
                step*8u-8u+shape;
        else if((int32_t)shape<8)image=base+step*8u-8u+shape;
        else image=base+109u+(shape&1u);
    }else if(mode==1 && c->data->roofLayers[(uint32_t)kind*6u+layer])
        image=s->groups[ImageGroupPyramidRoof].firstImage+(5u-step)*8u+shape;
    else image=base+(11u-step)*8u+shape;
    if((b->pyramidRamp1Height==0 && b->pyramidRamp2Height==0) || workImage==0)
        b->pyramidWorkerImage=0;
    else{
        const uint32_t style=mode==1 && c->data->roofLayers[(uint32_t)kind*6u+b->pyramidWorkRow]?
            1u:(mode==3?2u:0u);
        if(b->pyramidRamp1Height)WorkerOffset(c->data,&b->pyramidWorkerXA,
            &b->pyramidWorkerYA,b->pyramidRamp1Height,workShape,style);
        if(b->pyramidRamp2Height)WorkerOffset(c->data,&b->pyramidWorkerXB,
            &b->pyramidWorkerYB,b->pyramidRamp2Height,workShape,style);
        b->pyramidWorkerImage=workImage;
    }
    if(!groundOnly){
        MapPlaceSurfaceSquare(s,(uint16_t)id,b->x,b->y,b->size,b->size,image,TerrainFlagBuilding);
        return;
    }
    for(uint32_t i=0;i<4;++i){
        const uint32_t tile=(uint32_t)b->gridOffset+c->data->quad[i];
        s->buildingIds[tile]=(int16_t)id;
        s->map->terrain[tile]=(s->map->terrain[tile]&~(uint32_t)TerrainFlagMonumentSite)|TerrainFlagBuilding;
        (void)PyramidSetConstructionTileImage(s,id,tile,
            *s->pyramidStyle==5?5:10,1);
    }
}

/* Reused whole Unit02146 C, native004F4160. */
void PyramidUpdateFinishedPiece(PyramidImageContext *c,
    int32_t id,int32_t rotation,int32_t kind)
{
    MapSurfaceContext *const s=c->surface;
    BuildingRecord *const b=&s->buildings[id];
    const PyramidSpecialStageTable *const table=
        &(*s->pyramidStyle==5?s->pyramidStyleFive:s->pyramidRegular)[kind];
    uint32_t phase=b->pyramidWorkPhase;
    (void)rotation;
    if(phase==3){
        for(int32_t i=0;i<table->count;++i)if(table->entries[i].part==b->subtype){
            const uint32_t tile=(uint32_t)b->gridOffset+(uint32_t)table->entries[i].tileOffset;
            s->imageIds[tile]=s->groups[ImageGroupMonumentFloor].firstImage;
            if(s->random[tile]&1u)s->propertyFlags[tile]|=0x20u;
            return;
        }
    }else if(phase==4){
        const uint32_t tile=(uint32_t)b->gridOffset,mask=b->pyramidPrepMask;
        for(uint32_t i=0;i<4;++i)if(mask&(1u<<i))
            s->map->terrain[tile+c->data->quad[i]]&=~(uint32_t)(TerrainFlagTree|TerrainFlagShrub|TerrainFlagGroundwater);
    }else if(phase>=5 && phase<=10){
        for(uint32_t i=0;i<4;++i){
            const uint32_t tile=(uint32_t)b->gridOffset+c->data->quad[i];
            phase=b->pyramidWorkPhase;
            (void)PyramidSetConstructionTileImage(s,id,tile,
                (int32_t)(phase-((b->pyramidPrepMask&(1u<<i))?0u:1u)),1);
        }
    }else if(phase==11){
        const int32_t view=*s->orientation/2;
        const uint32_t image=s->groups[ImageGroupPyramidCorner].firstImage+c->data->corners[view][b->subtype];
        MapPlaceSurfaceSquare(s,(uint16_t)id,b->x,b->y,b->size,b->size,image,TerrainFlagBuilding);
    }
}

/* Reused whole Unit02092 C, native004EE4A0. */
void PyramidRefreshPartImages(PyramidImageContext *c,int32_t root)
{
    MapSurfaceContext *const s=c->surface;
    BuildingRecord *const b=&s->buildings[root];
    const int32_t kind=b->pyramidSizeVariant,rotation=*s->orientation/2;
    uint32_t current=(uint32_t)root;
    for(;;){
        const uint32_t limit=(uint32_t)root+
            (*s->pyramidStyle==5?c->mastabaCounts:c->regularCounts)[kind];
        if((int32_t)current>=(int32_t)limit)break;
        PyramidUpdatePieceImage(c,(int32_t)current,rotation,kind);++current;
    }
    if(PyramidHasComplexTemple((int32_t)*s->pyramidStyle,
            s->pyramidComplexOffsets,kind)){
        const int32_t relative=(int32_t)((uint32_t)s->pyramidComplexOffsets[kind]+
            (uint32_t)b->gridOffset-(uint32_t)s->map->origin);
        PyramidMapSegmentUpdate(s,relative%228,relative/228,4,0);
    }
}

static void Refresh(void *data,int32_t root)
{PyramidRefreshPartImages(data,root);}
void RotatedBindPyramidImage(RotatedBuildingOperations *ops,
    PyramidImageContext *c)
{ops->pyramid=Refresh;ops->pyramidUserData=c;}
