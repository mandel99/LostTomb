#include "pharaoh/walker/fishing_trade_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
_Static_assert(sizeof(PharaohWalkerPhraseResource)==0x58 && offsetof(PharaohWalkerPhraseResource,native_77af04)==4,"resource stride");
_Static_assert(sizeof(PharaohWalkerQueryRecord)==0x184 && offsetof(PharaohWalkerQueryRecord,destination_payload_074)==0x74,"walker payload");
_Static_assert(sizeof(PharaohBuildingTypeRecord)==0x108 && offsetof(PharaohBuildingTypeRecord,runtime_value_b4)==0xb4,"boat ID");
/* 0x00495840 */
int32_t pharaoh_fishing_trade_select_destination(const PharaohFishingTradeLive *c,int32_t building_id)
{
    const PharaohBuildingTypeRecord *b=&c->buildings[building_id];
    int32_t boat_id=b->runtime_value_b4;
    if (!boat_id) return 0;
    PharaohWalkerQueryRecord *boat=&c->walkers[boat_id];
    if (boat->action_state!=FishingBoatActionFishing || (int16_t)boat->destination_payload_074<=0) return 0;
    if ((int32_t)c->resources[boat->trader_record_id].native_77af04>=12) return 0;
    PharaohWalkerQueryRecord *w=&c->walkers[*c->current_walker];
    int32_t dest=c->select_destination(c->user,w->x,w->y,boat->reserved_06e[0],b->distance_from_entry,b->road_network_id);
    if (!dest) return 0;
    w=&c->walkers[*c->current_walker];
    int16_t y=(int16_t)*c->result_y;
    w->entertainment_building_id=(int16_t)dest;
    int16_t x=(int16_t)*c->result_x;
    w->wait_ticks=0;
    /* The native code allows subtracting four from a positive value below four. */
    boat->destination_payload_074=(uint16_t)(boat->destination_payload_074-4u);
    w->action_state=9;
    w->destination_x=x;
    int32_t player=*c->current_player;
    w->destination_y=y;
    w->resource_id=(uint8_t)(((const PharaohScenarioPlayerRuntime *)(const void *)c->players+player)->trade_import_resource);
    return 1;
}
