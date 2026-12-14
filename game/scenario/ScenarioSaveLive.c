#include "scenario/ScenarioSaveLive.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "commerce/EmpireRouteGeometry.h"
#include "map/SceneGrid.h"
#include <string.h>
#include <stddef.h>
#include "ui/WarningIds.h"
_Static_assert(sizeof(EmpireRouteRecord)==0x144,"route stride");
_Static_assert(offsetof(EmpireRouteRecord,pointCount)==0x141,"route point count");
/* Forward native REP MOVSD, then MOVSB. Source and destination can overlap. */
static void CopyString(uint8_t *dst,const uint8_t *src, size_t n){
    while(n>=4){uint32_t x;memcpy(&x,src,4);memcpy(dst,&x,4);src+=4;dst+=4;n-=4;}
    while(n--)*dst++=*src++;
}
static void ClearRouteBuffers(const ScenarioSaveLive *c){
    c->routes[0].pointCount=0;c->routes[0].pathLength=0;
    for(int i=0;i<50;++i){EmpireRouteRecord *r=c->routes+i;
        if(r->path){CrtFree(c->heap,(void *)(uintptr_t)r->path);r->path=0;r->pathCapacity=0;}
    }
}
static void WriteChunks(const ScenarioSaveLive *c,uint32_t fd,const ScenarioWriteChunkLive *src,uint32_t count){
    memset(c->workingChunks,0,300*sizeof(*src));
    memcpy(c->workingChunks,src,count*sizeof(*src));
    *c->chunkCount=count;
    /* The original iterates the source descriptor table, not its copied working table. */
    for(uint32_t i=0;i<count;++i){uint32_t bytes=src[i].size*src[i].count;
        if(src[i].compressed) (void)CompressedChunkWrite(c->compression,fd,src[i].data,(int32_t)bytes);
        else (void)CrtWriteDescriptorLive(c->write,fd,src[i].data,bytes);
    }
}
static int32_t AbsDiff(int16_t a,int16_t b){int32_t d=(int32_t)a-b;return d<0?-d:d;}
static int16_t Coordinate(const EmpireRouteRecord *r,int i,int axis){int16_t v;memcpy(&v,r->points+i*6+axis*2,2);return v;}
static void RebuildRoutes(const ScenarioSaveLive *c){
    for(int i=0;i<50;++i){EmpireRouteRecord *r=c->routes+i;
        if(r->path||r->pathCapacity||r->pointCount>50||r->kind>2||r->step<1||r->step>50){
            r->pathLength=0;r->path=0;r->pointCount=0;r->pathCapacity=0;r->step=5;r->inUse=0;r->firstObject=-1;r->lastObject=-1;r->kind=1;continue;
        }
        int32_t count=0;
        for(int p=1,limit=r->pointCount;p<limit;++p){int32_t dx=AbsDiff(Coordinate(r,p-1,0),Coordinate(r,p,0)),dy=AbsDiff(Coordinate(r,p-1,1),Coordinate(r,p,1));count+=1+(dx>dy?dx:dy);}
        if(count>r->pathCapacity&&r->pathCapacity<count+50){int32_t capacity=count+50;
            if(r->path){CrtFree(c->heap,(void *)(uintptr_t)r->path);r->path=0;}
            r->path=(uint32_t)(uintptr_t)CrtOperatorNew(c->heap,(uint32_t)capacity*6u);r->pathCapacity=capacity;
        }
        r->pathLength=count;int32_t generated=0;int p=1;
        for(;p<r->pointCount;++p){if(generated>r->pathLength)break;
            generated=(int32_t)((uint32_t)generated+(uint32_t)EmpireRouteSegmentGenerateSamples(r,p-1,p,(uint32_t)generated));}
        if(p>=r->pointCount){r->pathLength=generated;c->bindRoute(r);}
    }
}
/* 004D4E20: full save closes the descriptor before posting warning/rebuilding routes. */
int32_t ScenarioSaveFullLive(const ScenarioSaveLive *c,const char *path){
    SavedHistoriesTransfer(c->histories,c->snapshots,0,c->historyMemory);
    size_t n=strlen((const char *)c->formatSource)+1;*c->version=0xa0;CopyString(c->formatName,c->formatSource,n);
    CopyString(c->savedFilename,c->currentFilename,strlen((const char *)c->currentFilename)+1);
    FileDirectoryReset(c->directory);
    MapTerrainShrubToTree(&(MapTerrainRowsContext){c->terrain,c->rowCount,c->rowXStart,c->rowXEnd,c->rowStartOffset});
    ClearRouteBuffers(c);
    uint32_t fd=CrtOpenDefaultSharing(c->openShared,path,0x8301,0x180);
    if(fd==UINT32_MAX)return 1;
    WriteChunks(c,fd,c->fullChunks,181);
    (void)CrtCloseDescriptor(c->lowio,fd);CityWarningPost(c->warning,WarningGameSaved);
    RebuildRoutes(c);return 0;
}
/* 004D5520: short save opens before the terrain updates and closes after rebuilding. */
int32_t ScenarioSaveShortLive(const ScenarioSaveLive *c,const char *path){
    uint32_t image=*c->imageA;*c->imageCopyA=image;*c->imageCopyA2=image+2;*c->imageCopyB=*c->imageB;
    *c->mapFlag=0;*c->mapCounter=0;FileDirectoryReset(c->directory);
    size_t n=strlen((const char *)c->formatSource)+1;
    size_t dwords=n&~(size_t)3;CopyString(c->formatName,c->formatSource,dwords);*c->version=0xa0;
    CopyString(c->formatName+dwords,c->formatSource+dwords,n-dwords);
    uint32_t fd=CrtOpenDefaultSharing(c->openShared,path,0x8301,0x180);if(fd==UINT32_MAX)return 1;
    MapNormalizeFloodplainAll(c->surface);MapRevalidateWaterImages(c->surface);MapFertilityRefreshAll(c->fertility);
    MapTerrainShrubToTree(&(MapTerrainRowsContext){c->terrain,c->rowCount,c->rowXStart,c->rowXEnd,c->rowStartOffset});
    ClearRouteBuffers(c);WriteChunks(c,fd,c->shortChunks,24);RebuildRoutes(c);
    (void)CrtCloseDescriptor(c->lowio,fd);return 0;
}
