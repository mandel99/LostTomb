#include "pharaoh/editor/route_remove_point_live.h"
#include "pharaoh/core/x87_numeric.h"
static int32_t magnitude(int32_t v) {return v<0?-v:v;}
/* Shared resampling body of 0x004DD930 and 0x00407D40. It returns 0 when
   the samples outgrow the estimate, before the cities are bound. */
static uint8_t resample_route(const PharaohRouteRemoveContext *c,PharaohEditorRoute *route) {
    int32_t estimate=0;
    const uint8_t count=route->point_count;
    for(int32_t i=1;i<count;++i) {
        int32_t dx=magnitude((int32_t)route->points[i].x-route->points[i-1].x);
        int32_t dy=magnitude((int32_t)route->points[i].y-route->points[i-1].y);
        estimate+=(dx>dy?dx:dy)+1;
    }
    if(route->capacity<estimate && route->capacity<estimate+50) {
        int32_t capacity=estimate+50;
        if(route->samples) {pharaoh_crt_free(c->heap,route->samples);route->samples=0;}
        route->samples=pharaoh_crt_operator_new(c->heap,(uint32_t)capacity*6u);
        route->capacity=capacity;
    }
    route->sample_count=estimate;
    int32_t written=0;
    for(int32_t i=1;i<route->point_count;++i) {
        if(written>route->sample_count) return 0;
        int32_t x=route->points[i-1].x,y=route->points[i-1].y;
        int32_t dx=(int32_t)route->points[i].x-x,dy=(int32_t)route->points[i].y-y;
        uint32_t length=pharaoh_x87_route_length(dx,dy);
        if(length==0 || !route->spacing) continue;
        uint32_t ratio_y=pharaoh_x87_route_ratio(dy,length);
        uint32_t ratio_x=pharaoh_x87_route_ratio(dx,length);
        /* All lengths are finite and nonnegative for signed 16-bit coordinates. */
        union {uint32_t bits;float number;} l={length};
        for(int32_t distance=0;(double)distance<=(double)l.number;) {
            PharaohFloat80 coord;
            pharaoh_x87_route_coordinate(x,ratio_x,distance,&coord);
            uint16_t sx=(uint16_t)pharaoh_x87_truncate80(&coord);
            route->samples[written].x=(int16_t)sx;
            pharaoh_x87_route_coordinate(y,ratio_y,distance,&coord);
            uint16_t sy=(uint16_t)pharaoh_x87_truncate80(&coord);
            route->samples[written].y=(int16_t)sy;
            route->samples[written].segment=(uint8_t)(i-1);
            /* Native does not initialize sample padding or check capacity per sample. */
            distance+=route->spacing;
            ++written;
        }
    }
    route->sample_count=written;
    pharaoh_editor_route_bind_cities(route,c->objects,c->images,c->image_count);
    return 1;
}
uint8_t pharaoh_editor_route_remove_point_live(const PharaohRouteRemoveContext *c,PharaohEditorRoute *route,int32_t point) {
    if(point<0 || point>=route->point_count) return 0;
    --route->point_count;
    for(int32_t i=point;i<route->point_count;++i) route->points[i]=route->points[i+1];
    return resample_route(c,route);
}
void pharaoh_editor_route_apply_spacing_live(const PharaohRouteSpacingContext *c) {
    const PharaohRouteRemoveContext resample={c->heap,c->objects,c->images,c->image_count};
    (void)resample_route(&resample,&c->routes[*c->selected_route]);
    *c->route_edit_active=0;
}
