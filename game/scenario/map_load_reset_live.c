#include "pharaoh/scenario/map_load_reset_live.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/runtime/platform_measure_speed.h"
_Static_assert(sizeof(PharaohEmpireHitObject)==98,"hit object stride");
_Static_assert(sizeof(PharaohRouteResetRecord)==106,"route stride");
/* 004D5980; final native JMP delegates to current-player block clear. */
void pharaoh_map_load_reset_live(PharaohMapLoadResetContext *c){
    pharaoh_memory_fill_bytes(c->images,0x32c40,0);
    pharaoh_map_terrain_shrub_to_tree(&(PharaohMapTerrainRowsContext){c->terrain,c->row_count,c->row_x_start,c->row_x_end,c->row_start_offset});
    pharaoh_floodplain_settings_initialize(c->flood_settings);
    if(*c->version<0x91){*c->pending=1;pharaoh_map_revalidate_water_images(c->surface);}
    for(unsigned i=0;i<0x32c4;++i)c->scratch[i]=UINT32_MAX;
    pharaoh_actor_walking_no_operation();c->update_map(c->user);
    pharaoh_floods_build(c->flood_build,0,0,(int32_t)((uint32_t)*c->width-1u),(int32_t)((uint32_t)*c->height-1u));
    for(int32_t i=0;i<*c->event_count;++i)(void)pharaoh_scenario_event_reset(&c->events[i],c->event_random,*c->entry_x,*c->entry_y);
    for(int32_t i=0;i<150;++i)c->events[i].id=(int16_t)i;
    pharaoh_scene_load_obelisk_libraries(c->assets);
    PharaohScenarioPlayerRuntime *p=(PharaohScenarioPlayerRuntime*)(void*)c->players+*c->player;
    p->festival_square_placed=0;p->festival_square_x=-1;p->festival_square_y=-1;
    pharaoh_empire_refresh_object_images(c->empire);pharaoh_empire_refresh_city_image_dimensions(c->empire);
    for(unsigned i=0;i<200;++i)if(c->hit_objects[i].in_use&&c->hit_objects[i].type==1)c->hit_objects[i].reserved_18[3]=0;
    for(unsigned i=0;i<60;++i)c->route_views[i].bytes[0]=0;
    *c->version=0xa0;pharaoh_city_view_calculate_map_bounds(c->view);
    *c->type_b6_count=pharaoh_building_count_active_type_b6(c->buildings,*c->highest_id);
    pharaoh_native_current_player_block_clear_004d4040((uint8_t*)(void*)((PharaohScenarioPlayerRuntime*)(void*)c->players+*c->player));
}
