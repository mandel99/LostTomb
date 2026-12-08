#include "pharaoh/map/animal_neighbor_live.h"
#include "pharaoh/ui/unit_command_ui.h"
uint8_t pharaoh_map_animal_neighbor_live(const PharaohAnimalNeighborLive *c,int32_t x,int32_t y,int32_t from_x,int32_t from_y,int32_t *out_x,int32_t *out_y){
    const PharaohAnimalRoutingContext *r=c->routing;
    /* Native x steps run opposite to the tile offsets; the stored target keeps them. */
    const int32_t dy[8]={-1,-1,0,1,1,1,0,-1},dx[8]={0,-1,-1,-1,0,1,1,1};
    const int32_t offset[8]={-228,-227,1,229,228,227,-1,-229};
    PharaohUnitDirectionResult result=pharaoh_unit_target_direction(from_x,from_y,x,y);
    if(result.status!=PHARAOH_PERCENTAGE_SCALE_VALUE){c->divide_fault();return 0;}
    int32_t dir=result.direction,end=(dir+7)&7;
    int32_t base=(int32_t)((uint32_t)*r->grid_origin+(uint32_t)y*228u+(uint32_t)x);
    while(dir!=end){
        int32_t cell=(int32_t)((uint32_t)base+(uint32_t)offset[dir]);
        if(!r->blocked[cell]){uint32_t terrain=r->terrain[cell];
            if(!(terrain&0x80000)&& (uint8_t)pharaoh_editor_terrain_kind_result(r->terrain_kind,terrain,1)){
                *out_x=(int32_t)((uint32_t)x+(uint32_t)dx[dir]);
                *out_y=(int32_t)((uint32_t)y+(uint32_t)dy[dir]);
                if(pharaoh_map_routing_animal_can_travel(r,x,y,*out_x,*out_y))return 1;
            }
        }
        dir=(dir+1)&7;
    }
    return 0;
}
