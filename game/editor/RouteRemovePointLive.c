#include "editor/RouteRemovePointLive.h"
#include "core/X87Numeric.h"
#include "commerce/EmpireQueries.h"
static int32_t Magnitude(int32_t v) {return v<0?-v:v;}
/* Shared resampling body of 0x004DD930 and 0x00407D40. It returns 0 when
   the samples outgrow the estimate, before the cities are bound. */
static uint8_t ResampleRoute(const RouteRemoveContext *c,EmpireRoute *route) {
    int32_t estimate=0;
    const uint8_t count=route->pointCount;
    for(int32_t i=1;i<count;++i) {
        int32_t dx=Magnitude((int32_t)route->points[i].x-route->points[i-1].x);
        int32_t dy=Magnitude((int32_t)route->points[i].y-route->points[i-1].y);
        estimate+=(dx>dy?dx:dy)+1;
    }
    if(route->pathCapacity<estimate && route->pathCapacity<estimate+50) {
        int32_t capacity=estimate+50;
        if(route->path) {CrtFree(c->heap,route->path);route->path=0;}
        route->path=CrtOperatorNew(c->heap,(uint32_t)capacity*6u);
        route->pathCapacity=capacity;
    }
    route->pathLength=estimate;
    int32_t written=0;
    for(int32_t i=1;i<route->pointCount;++i) {
        if(written>route->pathLength) return 0;
        int32_t x=route->points[i-1].x,y=route->points[i-1].y;
        int32_t dx=(int32_t)route->points[i].x-x,dy=(int32_t)route->points[i].y-y;
        uint32_t length=X87RouteLength(dx,dy);
        if(length==0 || !route->step) continue;
        uint32_t ratioY=X87RouteRatio(dy,length);
        uint32_t ratioX=X87RouteRatio(dx,length);
        /* All lengths are finite and nonnegative for signed 16-bit coordinates. */
        union {uint32_t bits;float number;} l={length};
        for(int32_t distance=0;(double)distance<=(double)l.number;) {
            Float80 coord;
            X87RouteCoordinate(x,ratioX,distance,&coord);
            uint16_t sx=(uint16_t)X87Truncate80(&coord);
            route->path[written].x=(int16_t)sx;
            X87RouteCoordinate(y,ratioY,distance,&coord);
            uint16_t sy=(uint16_t)X87Truncate80(&coord);
            route->path[written].y=(int16_t)sy;
            route->path[written].segment=(uint8_t)(i-1);
            /* Native does not initialize sample padding or check capacity per sample. */
            distance+=route->step;
            ++written;
        }
    }
    route->pathLength=written;
    EditorRouteBindCities(route,c->objects,c->images,c->imageCount);
    return 1;
}
uint8_t EditorRouteRemovePointLive(const RouteRemoveContext *c,EmpireRoute *route,int32_t point) {
    if(point<0 || point>=route->pointCount) return 0;
    --route->pointCount;
    for(int32_t i=point;i<route->pointCount;++i) route->points[i]=route->points[i+1];
    return ResampleRoute(c,route);
}
void EditorRouteApplySpacingLive(const RouteSpacingContext *c) {
    const RouteRemoveContext resample={c->heap,c->objects,c->images,c->imageCount};
    (void)ResampleRoute(&resample,&c->routes[*c->selectedRoute]);
    *c->routeEditActive=0;
}
