#include "scenario/SavedRoutes.h"
#include "core/X87Numeric.h"
#include "commerce/EmpireQueries.h"

_Static_assert(sizeof(RouteMapObject)==98 &&
    offsetof(RouteMapObject,image)==12,"native route map object");
_Static_assert(sizeof(RouteImage)==64 &&
    offsetof(RouteImage,width)==12,"native route image view");

/* Reused WorldRouteGeometry C. Possible original bug: the Chebyshev estimate
 * plus50 can be smaller than the Euclidean sample count at spacing1. Retain
 * the native allocation and guard rather than inventing another policy. */
uint8_t SavedRouteRebuild(EditorRoute *r,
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
    const int32_t capacity=r->capacity<estimate ?
        (int32_t)((uint32_t)estimate+50u):r->capacity;
    if(capacity>r->capacity) {
        if(r->samples!=NULL) {
            c->release(c->userData,r->samples);
            r->samples=NULL;
        }
        r->samples=c->allocate(c->userData,(uint32_t)capacity*6u);
        r->capacity=capacity;
    }
    r->sampleCount=estimate;
    for(uint32_t i=1;i<r->pointCount;++i) {
        const int32_t x=r->points[i-1].x,y=r->points[i-1].y;
        const int32_t dx=(int32_t)r->points[i].x-x;
        const int32_t dy=(int32_t)r->points[i].y-y;
        uint32_t distance=0,emitted=0;
        if((int32_t)used>r->sampleCount)return 0;
        const uint32_t length=X87RouteLength(dx,dy);
        if((length&0x7fffffffu)!=0 && r->spacing!=0) {
            const uint32_t ratioY=X87RouteRatio(dy,length);
            const uint32_t ratioX=X87RouteRatio(dx,length);
            if(X87RouteCompare(0,length)&0x4100u) {
                do {
                    Float80 value;
                    X87RouteCoordinate(x,ratioX,(int32_t)distance,&value);
                    r->samples[used+emitted].x=(int16_t)X87Truncate80(&value);
                    X87RouteCoordinate(y,ratioY,(int32_t)distance,&value);
                    r->samples[used+emitted].y=(int16_t)X87Truncate80(&value);
                    r->samples[used+emitted].segment=(uint8_t)(i-1);
                    distance+=r->spacing;
                    ++emitted;
                } while(X87RouteCompare((int32_t)distance,length)&0x4100u);
            }
        }
        used+=emitted;
    }
    r->sampleCount=(int32_t)used;
    SavedRouteBindCities(r,c);
    return 1;
}

/* 00407F90, the tail the rebuild 004D4720 shares with the saved-game write
   004D4E20: the first and last map object each end of the route touches. */
void SavedRouteBindCities(EditorRoute *r,
    const SavedRouteBindings *c)
{
    r->firstCity=-1;
    r->lastCity=-1;
    if(r->pointCount!=0) {
        const EditorRoutePoint *first=&r->points[0];
        const EditorRoutePoint *last=&r->points[r->pointCount-1u];
        for(int32_t i=0;i<200;++i) {
            const RouteMapObject *o=&c->objects[i];
            if(o->kind!=EmpireObjectCity || o->inUse==0)continue;
            const int32_t image=o->image<c->imageCount?o->image:0;
            const int32_t right=o->x+c->images[image].width;
            const int32_t bottom=o->y+c->images[image].height;
            if(first->x>=o->x && first->x<=right && first->y>=o->y && first->y<=bottom)
                r->firstCity=(int16_t)i;
            if(last->x>=o->x && last->x<=right && last->y>=o->y && last->y<=bottom)
                r->lastCity=(int16_t)i;
        }
    }
}

static void ReleaseSamples(void *data,void *samples)
{
    SavedRouteBindings *c=data;
    c->release(c->userData,samples);
}
static void RebuildSamples(void *data,EditorRoute *route)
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
