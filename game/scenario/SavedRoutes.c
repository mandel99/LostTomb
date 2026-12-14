#include "scenario/SavedRoutes.h"
#include "core/X87Numeric.h"
#include "commerce/EmpireQueries.h"

/* Reused WorldRouteGeometry C. Possible original bug: the Chebyshev estimate
 * plus50 can be smaller than the Euclidean sample count at spacing1. Retain
 * the native allocation and guard rather than inventing another policy. */
uint8_t SavedRouteRebuild(EmpireRoute *r,
    const SavedRouteBindings *c)
{
    int32_t estimate=0;
    uint32_t used=0;
    for(uint32_t i=1;i<r->pointCount;++i) {
        int32_t dx=(int32_t)r->points[i].x-r->points[i-1].x;
        int32_t dy=(int32_t)r->points[i].y-r->points[i-1].y;
        if(dx<0)dx=-dx;
        if(dy<0)dy=-dy;
        estimate=(int32_t)((uint32_t)estimate+1u+(uint32_t)(dx>dy?dx:dy));
    }
    const int32_t capacity=r->pathCapacity<estimate ?
        (int32_t)((uint32_t)estimate+50u):r->pathCapacity;
    if(capacity>r->pathCapacity) {
        if(r->path!=NULL) {
            c->release(c->userData,r->path);
            r->path=NULL;
        }
        r->path=c->allocate(c->userData,(uint32_t)capacity*6u);
        r->pathCapacity=capacity;
    }
    r->pathLength=estimate;
    for(uint32_t i=1;i<r->pointCount;++i) {
        const int32_t x=r->points[i-1].x,y=r->points[i-1].y;
        const int32_t dx=(int32_t)r->points[i].x-x;
        const int32_t dy=(int32_t)r->points[i].y-y;
        uint32_t distance=0,emitted=0;
        if((int32_t)used>r->pathLength)return 0;
        const uint32_t length=X87RouteLength(dx,dy);
        if((length&0x7fffffffu)!=0 && r->step!=0) {
            const uint32_t ratioY=X87RouteRatio(dy,length);
            const uint32_t ratioX=X87RouteRatio(dx,length);
            if(X87RouteCompare(0,length)&0x4100u) {
                do {
                    Float80 value;
                    X87RouteCoordinate(x,ratioX,(int32_t)distance,&value);
                    r->path[used+emitted].x=(int16_t)X87Truncate80(&value);
                    X87RouteCoordinate(y,ratioY,(int32_t)distance,&value);
                    r->path[used+emitted].y=(int16_t)X87Truncate80(&value);
                    r->path[used+emitted].segment=(uint8_t)(i-1);
                    distance+=r->step;
                    ++emitted;
                } while(X87RouteCompare((int32_t)distance,length)&0x4100u);
            }
        }
        used+=emitted;
    }
    r->pathLength=(int32_t)used;
    SavedRouteBindCities(r,c);
    return 1;
}

/* 00407F90, the tail the rebuild 004D4720 shares with the saved-game write
   004D4E20: the first and last map object each end of the route touches. */
void SavedRouteBindCities(EmpireRoute *r,
    const SavedRouteBindings *c)
{
    r->firstObject=-1;
    r->lastObject=-1;
    if(r->pointCount!=0) {
        const EmpireRoutePoint *first=&r->points[0];
        const EmpireRoutePoint *last=&r->points[r->pointCount-1u];
        for(int32_t i=0;i<200;++i) {
            const EmpireObjectRecord *o=&c->objects[i];
            if(o->kind!=EmpireObjectCity || o->inUse==0)continue;
            const int32_t image=o->imageId<c->imageCount?o->imageId:0;
            const int32_t right=o->x+c->images[image].width;
            const int32_t bottom=o->y+c->images[image].height;
            if(first->x>=o->x && first->x<=right && first->y>=o->y && first->y<=bottom)
                r->firstObject=(int16_t)i;
            if(last->x>=o->x && last->x<=right && last->y>=o->y && last->y<=bottom)
                r->lastObject=(int16_t)i;
        }
    }
}

static void ReleaseSamples(void *data,void *samples)
{
    SavedRouteBindings *c=data;
    c->release(c->userData,samples);
}
static void RebuildSamples(void *data,EmpireRoute *route)
{
    (void)SavedRouteRebuild(route,data);
}
void SavedGameBindRouteSamples(SavedGameReadOperations *ops,
    SavedRouteBindings *bindings)
{
    ops->freeRouteSamples=ReleaseSamples;
    ops->rebuildRoute=RebuildSamples;
    ops->routeUserData=bindings;
}
