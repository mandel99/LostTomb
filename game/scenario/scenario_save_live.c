#include "pharaoh/scenario/scenario_save_live.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/commerce/empire_route_geometry.h"
#include "pharaoh/map/scene_grid.h"
#include <string.h>
#include <stddef.h>
#include "pharaoh/ui/warning_ids.h"
_Static_assert(sizeof(PharaohEmpireRouteRecord)==0x144,"route stride");
_Static_assert(offsetof(PharaohEmpireRouteRecord,point_count)==0x141,"route point count");
/* Forward native REP MOVSD, then MOVSB. Source and destination can overlap. */
static void copy_string(uint8_t *dst,const uint8_t *src, size_t n){
    while(n>=4){uint32_t x;memcpy(&x,src,4);memcpy(dst,&x,4);src+=4;dst+=4;n-=4;}
    while(n--)*dst++=*src++;
}
static void clear_route_buffers(const PharaohScenarioSaveLive *c){
    c->routes[0].point_count=0;c->routes[0].path_length=0;
    for(int i=0;i<50;++i){PharaohEmpireRouteRecord *r=c->routes+i;
        if(r->path){pharaoh_crt_free(c->heap,(void *)(uintptr_t)r->path);r->path=0;r->path_capacity=0;}
    }
}
static void write_chunks(const PharaohScenarioSaveLive *c,uint32_t fd,const PharaohScenarioWriteChunkLive *src,uint32_t count){
    memset(c->working_chunks,0,300*sizeof(*src));
    memcpy(c->working_chunks,src,count*sizeof(*src));
    *c->chunk_count=count;
    /* The original iterates the source descriptor table, not its copied working table. */
    for(uint32_t i=0;i<count;++i){uint32_t bytes=src[i].size*src[i].count;
        if(src[i].compressed) (void)pharaoh_compressed_chunk_write(c->compression,fd,src[i].data,(int32_t)bytes);
        else (void)pharaoh_crt_write_descriptor_live(c->write,fd,src[i].data,bytes);
    }
}
static int32_t abs_diff(int16_t a,int16_t b){int32_t d=(int32_t)a-b;return d<0?-d:d;}
static int16_t coordinate(const PharaohEmpireRouteRecord *r,int i,int axis){int16_t v;memcpy(&v,r->points+i*6+axis*2,2);return v;}
static void rebuild_routes(const PharaohScenarioSaveLive *c){
    for(int i=0;i<50;++i){PharaohEmpireRouteRecord *r=c->routes+i;
        if(r->path||r->path_capacity||r->point_count>50||r->kind>2||r->step<1||r->step>50){
            r->path_length=0;r->path=0;r->point_count=0;r->path_capacity=0;r->step=5;r->in_use=0;r->first_object=-1;r->last_object=-1;r->kind=1;continue;
        }
        int32_t count=0;
        for(int p=1,limit=r->point_count;p<limit;++p){int32_t dx=abs_diff(coordinate(r,p-1,0),coordinate(r,p,0)),dy=abs_diff(coordinate(r,p-1,1),coordinate(r,p,1));count+=1+(dx>dy?dx:dy);}
        if(count>r->path_capacity&&r->path_capacity<count+50){int32_t capacity=count+50;
            if(r->path){pharaoh_crt_free(c->heap,(void *)(uintptr_t)r->path);r->path=0;}
            r->path=(uint32_t)(uintptr_t)pharaoh_crt_operator_new(c->heap,(uint32_t)capacity*6u);r->path_capacity=capacity;
        }
        r->path_length=count;int32_t generated=0;int p=1;
        for(;p<r->point_count;++p){if(generated>r->path_length)break;
            generated=(int32_t)((uint32_t)generated+(uint32_t)pharaoh_empire_route_segment_generate_samples(r,p-1,p,(uint32_t)generated));}
        if(p>=r->point_count){r->path_length=generated;c->bind_route(r);}
    }
}
/* 004D4E20: full save closes the descriptor before posting warning/rebuilding routes. */
int32_t pharaoh_scenario_save_full_live(const PharaohScenarioSaveLive *c,const char *path){
    pharaoh_saved_histories_transfer(c->histories,c->snapshots,0,c->history_memory);
    size_t n=strlen((const char *)c->format_source)+1;*c->version=0xa0;copy_string(c->format_name,c->format_source,n);
    copy_string(c->saved_filename,c->current_filename,strlen((const char *)c->current_filename)+1);
    pharaoh_file_directory_reset(c->directory);
    pharaoh_map_terrain_shrub_to_tree(&(PharaohMapTerrainRowsContext){c->terrain,c->row_count,c->row_x_start,c->row_x_end,c->row_start_offset});
    clear_route_buffers(c);
    uint32_t fd=pharaoh_crt_open_default_sharing(c->open_shared,path,0x8301,0x180);
    if(fd==UINT32_MAX)return 1;
    write_chunks(c,fd,c->full_chunks,181);
    (void)pharaoh_crt_close_descriptor(c->lowio,fd);pharaoh_city_warning_post(c->warning,WarningGameSaved);
    rebuild_routes(c);return 0;
}
/* 004D5520: short save opens before the terrain updates and closes after rebuilding. */
int32_t pharaoh_scenario_save_short_live(const PharaohScenarioSaveLive *c,const char *path){
    uint32_t image=*c->image_a;*c->image_copy_a=image;*c->image_copy_a2=image+2;*c->image_copy_b=*c->image_b;
    *c->map_flag=0;*c->map_counter=0;pharaoh_file_directory_reset(c->directory);
    size_t n=strlen((const char *)c->format_source)+1;
    size_t dwords=n&~(size_t)3;copy_string(c->format_name,c->format_source,dwords);*c->version=0xa0;
    copy_string(c->format_name+dwords,c->format_source+dwords,n-dwords);
    uint32_t fd=pharaoh_crt_open_default_sharing(c->open_shared,path,0x8301,0x180);if(fd==UINT32_MAX)return 1;
    pharaoh_map_normalize_floodplain_all(c->surface);pharaoh_map_revalidate_water_images(c->surface);pharaoh_map_fertility_refresh_all(c->fertility);
    pharaoh_map_terrain_shrub_to_tree(&(PharaohMapTerrainRowsContext){c->terrain,c->row_count,c->row_x_start,c->row_x_end,c->row_start_offset});
    clear_route_buffers(c);write_chunks(c,fd,c->short_chunks,24);rebuild_routes(c);
    (void)pharaoh_crt_close_descriptor(c->lowio,fd);return 0;
}
