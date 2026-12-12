#include "pharaoh/walker/fishing_live.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <stddef.h>
#include "pharaoh/scenario/player_record.h"
_Static_assert(sizeof(PharaohWalkerQueryRecord) == 0x184, "walker stride");
_Static_assert(sizeof(PharaohBuildingTypeRecord) == 0x108, "building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord, runtime_value_b4) == 0xb4, "boat ID");
_Static_assert(offsetof(PharaohWalkerQueryRecord, reserved_06e) == 0x6e, "boat bytes");
int32_t pharaoh_fishing_select_destination(const PharaohFishingContext *c, int32_t building_id)
{
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    int32_t boat_id = b->runtime_value_b4;
    if (!boat_id) return 0;
    const PharaohWalkerQueryRecord *boat = &c->walkers[boat_id];
    if (boat->action_state != TradeShipActionDocked || boat->reserved_06e[1] >= 12) return 0;
    PharaohWalkerQueryRecord *w = &c->walkers[*c->current_walker];
    int32_t result = c->select_destination(c->user_data, w->x, w->y,
        boat->reserved_06e[0], b->distance_from_entry, b->road_network_id);
    if (!result) return 0;
    w = &c->walkers[*c->current_walker];
    int16_t y = (int16_t)*c->result_y;
    w->entertainment_building_id = (int16_t)result; /* native +0x5E, shared field */
    int16_t x = (int16_t)*c->result_x;
    w->action_state = DockerActionToExportYard;
    w->wait_ticks = 0;
    w->destination_x = x;
    int32_t player = *c->current_player;
    w->destination_y = y;
    w->resource_id = (uint8_t)(((const PharaohScenarioPlayerRuntime *)(const void *)c->players + player)->trade_export_resource);
    return 1;
}
void pharaoh_fishing_wait_at_building(const PharaohFishingContext *c, int32_t walker_id, int32_t building_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    w->wait_ticks = (int16_t)((uint16_t)w->wait_ticks + 1u);
    if (w->wait_ticks < 50) return;
    w->wait_ticks = 0;
    w->animation_frame = 0;
    if (!building_id) return;
    PharaohBuildingTypeRecord *b = &c->buildings[building_id];
    int32_t saved_x = *c->result_x, saved_y = *c->result_y;
    b->runtime_value_b4 = (int16_t)walker_id;
    uint8_t size = b->size;
    w->action_state = TransportShipActionMoving;
    (void)pharaoh_map_water_tile_next_to(c->map, b->x, b->y, size);
    int16_t sx = w->x, dx = (int16_t)*c->result_x;
    w->source_x = sx;
    int16_t sy = w->y, dy = (int16_t)*c->result_y;
    w->source_y = sy;
    w->destination_x = dx;
    w->destination_y = dy;
    *c->result_x = saved_x;
    *c->result_y = saved_y;
    pharaoh_walker_detach_slot_link(c->walkers, c->slot_walkers, walker_id);
}
