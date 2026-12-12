#include "pharaoh/walker/terrain_check_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184,"walker stride");
/* Native switch byte maps at 4B3B70 and 4B3BF0; jump targets checked in EXE. */
static const uint8_t ferry_kind[108]={0,0,0,1,2,2,2,2,1,2,1,1,1,2,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,2,2,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,1,2,2,2,1,1,1,2,2,2,1,2,2,2,2,1,2,2,2,0,2,2,2,2,2,2,2,2,2,2,1,2,2,1};
static const uint8_t fallback_kind[102]={0,4,4,4,4,0,4,1,1,1,4,0,0,0,0,0,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,0,2,4,4,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,3,4,0,4,4,4,0,0,0,4,4,4,0,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,4,4,4,4,0};
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void relocate(const PharaohTerrainCheckLive*c,int32_t id){
    PharaohWalkerQueryRecord*w=c->walkers+id;int32_t x=w->x,y=w->y;
    c->nearest(c->user,&x,&y);c->detach_tile(c->user,id);
    w->x=(int16_t)x;w->y=(int16_t)y;w->grid_offset=add(add(*c->map_origin,(int32_t)((uint32_t)y*228u)),x);w->progress_on_tile=15;
    c->attach_tile(c->user,id);
}
void pharaoh_walker_check_next_terrain_live(const PharaohTerrainCheckLive*c,int32_t id){
    PharaohWalkerQueryRecord*w=c->walkers+id;int8_t dir=(int8_t)w->direction;
    if(dir>=8||w->terrain_usage==11)return;
    int32_t tile=add(c->direction_offsets[dir],w->grid_offset),bid=c->building_ids[tile];uint32_t terrain=c->terrain[tile],masked=terrain&0xeefec75fu;
    if(w->is_boat){if(!(masked&4)||c->boat_routes[tile]<0)w->direction=WalkerDirectionReroute;return;}
    uint8_t usage=w->terrain_usage;
    if(usage==2){int8_t v=c->military_routes[tile];if(v<0)w->direction=WalkerDirectionReroute;else if(v!=0&&v!=5&&!(v==2&&(terrain&0x400u))){w->reserved_013=(uint8_t)dir;w->direction=11;if(!(*c->tick&3))c->heat(c->user,tile,(v==1||v==2)?10:v==3?200:400);}return;}
    if(usage==4){if(c->restricted_routes[tile]<0)w->direction=WalkerDirectionReroute;return;}
    int8_t land=c->land_routes[tile];if(usage==6){if(land==-1&&!(terrain&TerrainMaskWaterFloodplain))w->direction=WalkerDirectionReroute;return;}
    if((land==1||land==3)&&(w->type==WalkerTypeNone||(w->type>WalkerTypeHomeless&&w->type!=WalkerTypeFuneralWalker))){relocate(c,id);c->detach_slot(c->user,id);w->direction=WalkerDirectionReroute;}
    const PharaohBuildingTypeRecord*b=c->buildings+bid;
    if(masked&0x40000440u){if(*c->mode&&(masked&8)){switch(b->building_type){case BuildingMudGatehouse:case BuildingBrickGatehouse:case BuildingGatehouse:case BuildingMudGatehouseUp:case BuildingBrickGatehouseUp:case BuildingGatehouseUp:case BuildingRoadblock:w->direction=WalkerDirectionReroute;break;default:break;}}return;}
    if(masked&0xc000u){w->direction=WalkerDirectionReroute;return;}
    if(!(masked&8)){if((masked&4)||(masked&0x1000u))w->direction=WalkerDirectionReroute;return;}
    if(c->terrain[tile]&0x10000000u)return;
    int16_t type=b->building_type;if(type==BuildingTriumphalArch||(type==BuildingFortGround&&w->terrain_usage!=0)||(type==BuildingPyramid&&w->terrain_usage==7)||type==BuildingFestivalSquare)return;
    if(type!=BuildingFerryLanding||*c->mode){w->direction=WalkerDirectionReroute;return;}
    uint8_t wt=w->type;if(wt==0||wt>108){w->direction=WalkerDirectionReroute;return;}uint8_t branch=ferry_kind[wt-1];if(branch==0)return;if(branch==2){w->direction=WalkerDirectionReroute;return;}
    int32_t opposite=b->linked_ferry_building_id;uint8_t q=b->ferry_queue_id;int32_t result=c->find_ferry(c->user,id,bid);
    if(result==1){int32_t full=c->queue_full(c->user,q);
        if(!full&&b->num_workers>0&&c->buildings[opposite].num_workers>0){if(w->action_state==WalkerActionWaitingForFerry)return;c->queue_push(c->user,q,&id);w=c->walkers+id;w->action_state_before_6_7=w->action_state;w->action_state=7;c->detach_slot(c->user,id);c->walkers[b->walker_id].wait_ticks=0;return;}
        c->detach_slot(c->user,id);relocate(c,id);wt=w->type;if(wt>=4&&wt<=105){switch(fallback_kind[wt-4]){case 0:w->action_state=8;break;case 1:w->state=2;break;case 2:w->action_state=9;break;case 3:w->action_state=14;break;default:break;}}return;
    }
    if(result!=2){w->direction=WalkerDirectionReroute;return;}
    for(int i=0;i<3;i++){c->route_step(c->user,id);w->previous_direction=w->direction;w->route_progress=(int16_t)((uint16_t)w->route_progress+1u);c->move_next(c->user,id);if((int8_t)w->direction>=8)return;}
}
