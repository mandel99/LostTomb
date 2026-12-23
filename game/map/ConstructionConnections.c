#include "map/ConstructionConnections.h"
#include "building/ConstructionCommitSupport.h"
#include "core/MemoryStrings.h"
#include "map/OrientationIds.h"
#include "building/BuildingTypeIds.h"

static int32_t Add32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static uint32_t Distance32(int32_t a,int32_t b)
{return a>b?(uint32_t)a-(uint32_t)b:(uint32_t)b-(uint32_t)a;}

void ConstructionClearRouteFootprint(
    const ConstructionConnectionContext *c,uint32_t mode,
    int32_t x,int32_t y,int32_t width,int32_t height)
{
    MapSurfaceContext *s=c->footprint->surface;
    if(x<0 || y<0)return;
    if(Add32(x,Add32(width,-1))>=s->map->width)return;
    if(Add32(y,Add32(height,-1))>=s->map->height)return;
    const uint32_t cell=(uint32_t)s->map->origin+(uint32_t)y*228u+(uint32_t)x;
    *s->currentTile=cell;
    for(int32_t row=0;row<height;++row)
        for(int32_t col=0;col<width;++col)
            if(mode==0)c->routes->distances[cell+c->footprints[row][col].gridOffset]=0;
}

static int32_t EndpointStatus(const ConstructionConnectionContext *c,
    int32_t x,int32_t y)
{
    MapSurfaceContext *s=c->footprint->surface;
    const uint32_t tile=(uint32_t)s->map->origin+(uint32_t)y*228u+(uint32_t)x-229u;
    const int32_t offsets[4]={(int32_t)c->footprints[0][0].gridOffset,
        (int32_t)c->footprints[0][1].gridOffset,
        (int32_t)c->footprints[1][0].gridOffset,
        (int32_t)c->footprints[1][1].gridOffset};
    if(BuildingIsWaterLiftFootprint(s->buildingIds,s->buildings,
        offsets,(int32_t)tile))return 2;
    return MapEmptyRectangleFits(s,Add32(x,-1),Add32(y,-1),
        3,3,0xffff,0,1)?1:-1;
}

uint32_t ConstructionPlanConnection(
    const ConstructionConnectionContext *c,uint32_t preview,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2)
{
    MapSurfaceContext *s=c->footprint->surface;
    const uint32_t baseCost=(uint32_t)c->models[IrrigationDitch].cost;
    *c->previewCost=0;*c->startStatus=0;*c->endStatus=0;
    MemoryCopyForwardWords64(c->backup->savedTerrain,s->map->terrain,0x32c40);
    MemoryCopyForwardWords64(c->backup->savedBytes[0],c->cleared,0xcb10);
    MapRestoreFreeTileImages(s,c->backup->savedImages);
    *c->deltaX=Distance32(x1,x2);*c->deltaY=Distance32(y1,y2);
    int32_t distance=(int32_t)*c->deltaX;
    if(distance<=(int32_t)*c->deltaY)distance=(int32_t)*c->deltaY;
    if(preview==0 || *c->dragStarted!=0) {
        if(distance>0)*c->startStatus=EndpointStatus(c,x1,y1);
    } else distance=0;
    *c->endStatus=EndpointStatus(c,x2,y2);
    if(*c->startStatus==-1 || *c->endStatus==-1 ||
       (*c->startStatus==1 && *c->endStatus==1 && distance<=2))return 0;
    if(distance==0) {
        *c->previewCost=(uint32_t)c->models[WaterLift].cost;
        return 1;
    }
    if(!MapConstructionDistances(c->routes,x1,y1,1))return 0;
    if(*c->startStatus!=0) {
        ConstructionClearRouteFootprint(c,0,Add32(x1,-1),Add32(y1,-1),3,3);
        ConstructionMarkFootprint(c->footprint,3,Add32(x1,-1),Add32(y1,-1),UINT32_MAX,1,1);
    }
    if(*c->endStatus!=0) {
        ConstructionClearRouteFootprint(c,0,Add32(x2,-1),Add32(y2,-1),3,3);
        ConstructionMarkFootprint(c->footprint,3,Add32(x2,-1),Add32(y2,-1),UINT32_MAX,1,1);
    }
    int32_t best=10000,start=0,end=0;
    for(int32_t a=0;a<4;++a)for(int32_t b=0;b<4;++b) {
        const uint32_t found=MapPlaceRoutedBuilding(c->walk,
            Add32(x1,c->endpoints[a][0]),Add32(y1,c->endpoints[a][1]),
            Add32(x2,c->endpoints[b][0]),Add32(y2,c->endpoints[b][1]),2);
        const int32_t count=(int32_t)*c->walk->tiles->placedCount;
        if(found && count!=0 && count<best){best=count;start=a;end=b;}
    }
    if(best==10000)return 0;
    (void)MapPlaceRoutedBuilding(c->walk,
        Add32(x1,c->endpoints[start][0]),Add32(y1,c->endpoints[start][1]),
        Add32(x2,c->endpoints[end][0]),Add32(y2,c->endpoints[end][1]),1);
    if(*c->startStatus==1)*c->previewCost+=(uint32_t)c->models[WaterLift].cost;
    if(*c->endStatus==1)*c->previewCost+=(uint32_t)c->models[WaterLift].cost;
    if(best!=0)*c->previewCost+=(uint32_t)best*baseCost;
    return 1;
}

uint32_t ConstructionFerryRouteIsValid(
    const FerryRouteQueryContext *c,int32_t x1,int32_t y1,
    int32_t x2,int32_t y2,uint32_t layout,int32_t orientation,
    int32_t wantedOrientation,uint32_t *path,int32_t *count)
{
    FerryMapContext *m=c->map;
    int32_t x=x1,y=y1;
    if(*m->orientation!=OrientationTop) {
        if(*m->orientation==OrientationLeft)y=Add32(y,-1);
        else {x=Add32(x,-1);if(*m->orientation==OrientationBottom)y=Add32(y,-1);}
    }
    if(!MapWaterTileNextTo(m,x,y,layout))return 0;
    const int32_t firstX=*m->resultX,firstY=*m->resultY;
    x=x2;y=y2;
    if(*c->ferryState==0 && *m->orientation!=OrientationTop) {
        if(*m->orientation==OrientationLeft)y=Add32(y,-1);
        else {x=Add32(x,-1);if(*m->orientation==OrientationBottom)y=Add32(y,-1);}
    }
    if(!MapWaterTileNextTo(m,x,y,layout))return 0;
    const int32_t lastX=*m->resultX,lastY=*m->resultY;
    (void)MapFerryWaterDistances(m,firstX,firstY,lastX,lastY);
    const int32_t length=MapWaterPath4dir(m,1001,firstX,firstY,lastX,lastY,0,path);
    *count=length;
    const int32_t limit=(int32_t)((uint32_t)*c->radius*2u);
    uint32_t matched=0;
    int32_t width=0,forward=0,backward=0;
    while(forward<=limit) {
        for(int32_t a=-width,b=width;a<=width;++a,--b) {
            int32_t dx=a,dy=backward;
            if(orientation!=OrientationTop) {
                if(orientation==OrientationRight){dx=forward;dy=b;}
                else if(orientation==OrientationBottom){dx=b;dy=forward;}
                else {dx=backward;dy=a;}
            }
            if(Add32(dx,x1)==x2 && Add32(dy,y1)==y2)matched=1;
        }
        if(++width>5)width=5;
        forward=Add32(forward,1);backward=Add32(backward,-1);
    }
    return orientation==wantedOrientation && length!=0 && matched;
}
