#include "pharaoh/military/legion_orders.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/military/formation_ids.h"
#include "pharaoh/walker/walker_type_ids.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohNativeLegionRecord) == 0x90 &&
    offsetof(PharaohNativeLegionRecord, maximum_walkers) == 0x29 &&
    offsetof(PharaohNativeLegionRecord, member_ids) == 0x08 &&
    offsetof(PharaohNativeLegionRecord, movement_mode) == 0x2a &&
    offsetof(PharaohNativeLegionRecord, months_deployed) == 0x2c &&
    offsetof(PharaohNativeLegionRecord, x) == 0x2e &&
    offsetof(PharaohNativeLegionRecord, destination_x) == 0x3a &&
    offsetof(PharaohNativeLegionRecord, destination_building_id) == 0x3e &&
    offsetof(PharaohNativeLegionRecord, kind) == 0x42 &&
    offsetof(PharaohNativeLegionRecord, recruit_type) == 0x46 &&
    offsetof(PharaohNativeLegionRecord, recent_fight) == 0x50 &&
    offsetof(PharaohNativeLegionRecord, missile_fired) == 0x5c &&
    offsetof(PharaohNativeLegionRecord, missile_attack_timeout) == 0x5e &&
    offsetof(PharaohNativeLegionRecord, previous_movement_mode) == 0x62 &&
    offsetof(PharaohNativeLegionRecord, cursed_by_seth) == 0x64 &&
    offsetof(PharaohNativeLegionRecord, months_low_morale) == 0x66 &&
    offsetof(PharaohNativeLegionRecord, herd_kind) == 0x69 &&
    offsetof(PharaohNativeLegionRecord, months_very_low_morale) == 0x73 &&
    offsetof(PharaohNativeLegionRecord, deployment_status) == 0x82,
    "native legion record layout");

_Static_assert(offsetof(PharaohWalkerQueryRecord, action_state) == 0x38 &&
    offsetof(PharaohWalkerQueryRecord, formation_id_60) == 0x60,
    "walker fields read by the legion natives");

enum {
    LegionGridStride = 228, BuildingRecordCount = 4000,
    RouteAnyTile = -2, RouteLandAnyTile = -1, RouteLandTileLimit = 600,
    EnemyStartDistance = 10000, EnemyMoveRings = 10,
    TerrainBlockedLow = 0x4, TerrainBlockedHigh = 0x1200
};

/* Buildings an invading army never chooses as its destination. */
static int32_t is_ignored_enemy_target(int32_t type)
{
    return type == BuildingMissionPost || type == BuildingNativeHut || type == BuildingNativeMeeting || type == BuildingNativeCrops || type == BuildingStorageYard ||
        type == BuildingStorageYardUp || type == BuildingFort;
}

/* Complete C translation of Pharaoh.exe 0x004BA690. */
void pharaoh_formation_set_enemy_destination(const PharaohLegionNativeContext *c,
    int32_t formation_id)
{
    PharaohNativeLegionRecord *f = &c->formations[formation_id];
    const uint32_t player = *c->current_player * (uint32_t)sizeof(PharaohScenarioPlayerRuntime);
    const int32_t meeting_x = *(const int32_t *)((const uint8_t *)c->player_meeting_x + player);
    const int32_t meeting_y = *(const int32_t *)((const uint8_t *)c->player_meeting_y + player);
    int32_t best_id = 0, best = EnemyStartDistance;
    c->build_routing(c->user_data, f->x, f->y, RouteAnyTile, RouteAnyTile);
    for (int32_t id = 1; id < BuildingRecordCount; ++id) {
        const PharaohBuildingTypeRecord *b = &c->buildings[id];
        int32_t dx, dy, distance;
        if (b->state != BuildingStateInUse || is_ignored_enemy_target(b->building_type) ||
            c->routing_distance[b->grid_offset] <= 0)
            continue;
        dx = meeting_x > b->x ? meeting_x - b->x : (meeting_x < b->x ? b->x - meeting_x : 0);
        *c->target_distance_x = dx;
        dy = meeting_y > b->y ? meeting_y - b->y : (meeting_y < b->y ? b->y - meeting_y : 0);
        *c->target_distance_y = dy;
        distance = dx >= dy ? dx : dy;
        if (distance < best) {
            best_id = id;
            best = distance;
        }
    }
    if (best_id > 0) {
        f->destination_x = c->buildings[best_id].x;
        f->destination_y = c->buildings[best_id].y;
        f->destination_building_id = (int16_t)best_id;
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA7E0: the free spot for a
   whole formation nearest to (x, y), searched in rings of up to 10 tiles. */
int32_t pharaoh_formation_enemy_move_to(const PharaohLegionNativeContext *c,
    int32_t formation_id, int32_t x, int32_t y)
{
    const PharaohNativeLegionRecord *f = &c->formations[formation_id];
    const int32_t count = f->member_count;
    const PharaohFormationLayoutSpot *spots =
        &c->layouts[f->movement_mode * PHARAOH_LEGION_WALKER_COUNT];
    const int32_t first = spots[0].x + spots[0].y * LegionGridStride;
    c->move_offsets[0] = 0;
    for (int32_t i = 1; i < count; ++i)
        c->move_offsets[i] = spots[i].x + spots[i].y * LegionGridStride - first;
    c->route_land(c->user_data, x, y, RouteLandAnyTile, RouteLandAnyTile, 0, RouteLandTileLimit);
    for (int32_t ring = 0; ring <= EnemyMoveRings; ++ring) {
        int32_t x_min = x - ring, x_max = x + ring, y_min = y - ring, y_max = y + ring;
        if (x_min < 0) x_min = 0;
        if (y_min < 0) y_min = 0;
        if (x_max >= *c->map_width) x_max = *c->map_width - 1;
        if (y_max >= *c->map_height) y_max = *c->map_height - 1;
        for (int32_t yy = y_min; yy <= y_max; ++yy) {
            const int32_t row = *c->grid_origin + yy * LegionGridStride;
            for (int32_t xx = x_min; xx <= x_max; ++xx) {
                int32_t k = 0;
                for (; k < count; ++k) {
                    const int32_t grid = row + xx + c->move_offsets[k];
                    const uint32_t terrain = c->terrain[grid];
                    const int32_t walker = c->walker_grid[grid];
                    if ((terrain & TerrainBlockedLow) || (terrain & TerrainBlockedHigh) ||
                        c->routing_distance[grid] <= 0)
                        break;
                    if (walker != 0 && c->walkers[walker].formation_id_60 != formation_id)
                        break;
                }
                if (k >= count) {
                    *c->result_x = xx;
                    *c->result_y = yy;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x004B76B0. */
void pharaoh_formation_update_recruit_type(const PharaohLegionNativeContext *c,
    int32_t building_id)
{
    const PharaohBuildingTypeRecord *fort = &c->buildings[building_id];
    PharaohNativeLegionRecord *legion = &c->formations[fort->formation_id];
    int32_t excess;
    legion->recruit_type = 0;
    if (legion->deployment_blocked == 0 || legion->cursed_by_seth != 0)
        return;
    if (legion->member_count == legion->maximum_walkers)
        return;
    if (legion->member_count < legion->maximum_walkers) {
        if (fort->subtype == WalkerTypeCharioteer) legion->recruit_type = LegionRecruitCharioteers;
        if (fort->subtype == WalkerTypeArcher) legion->recruit_type = LegionRecruitArchers;
        if (fort->subtype == WalkerTypeInfantry) legion->recruit_type = LegionRecruitInfantry;
        return;
    }
    excess = (int32_t)legion->member_count - legion->maximum_walkers;
    for (int32_t index = PHARAOH_LEGION_WALKER_COUNT - 1; index >= 0; --index) {
        const int32_t walker_id = legion->member_ids[index];
        if (walker_id > 0) {
            c->walkers[walker_id].action_state = SoldierActionDismissed;
            if (--excess < 1)
                break;
        }
    }
    c->calculate_figures(c->user_data);
}

/* Shared original morale algorithm; retain intermediate WORD publication. */
static void formation_morale_apply(int16_t kind,int16_t trained,uint8_t subtype,
    volatile int16_t *value,int16_t delta)
{
    int32_t maximum;
    if(kind==WalkerTypeCharioteer)maximum=trained!=0?100:80;
    else if(kind==WalkerTypeKingdomSoldier)maximum=100;
    else if(kind==WalkerTypeInfantry||kind==WalkerTypeArcher)maximum=trained!=0?80:60;
    else maximum=subtype==WalkerTypeCharioteer?80:70;
    *value=(int16_t)((uint16_t)*value+(uint16_t)delta);
    if(*value>maximum)*value=(int16_t)maximum;
    if(*value<0)*value=0;
}

void pharaoh_formation_change_morale(PharaohLegionOrderState *state,
    int32_t formation_id,int16_t delta)
{
    if(formation_id==0)return;
    PharaohLegionOrderFormation *f=&state->formations[(uint32_t)formation_id];
    formation_morale_apply(f->kind,f->has_military_training,f->subtype,&f->morale,delta);
}

__declspec(noinline) void pharaoh_formation_change_morale_native(PharaohNativeLegionRecord *formations,
    int32_t formation_id,int16_t delta)
{
    if(formation_id==0)return;
    PharaohNativeLegionRecord *f=&formations[formation_id];
    formation_morale_apply(f->strength_class,f->has_military_training,f->enemy_type,&f->morale,delta);
}

static void formations_change_morale_by_kind(PharaohNativeLegionRecord *formations,
    int16_t delta, uint8_t require_kind)
{
    for (int32_t formation_id = 1; formation_id <= PHARAOH_NATIVE_LEGION_COUNT; ++formation_id) {
        const PharaohNativeLegionRecord *formation = &formations[formation_id];
        if (formation->state == FormationStateInUse && formation->herd_kind == 0u &&
            (uint8_t)(formation->kind != 0u) == require_kind)
            pharaoh_formation_change_morale_native(formations, formation_id, delta);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B7C00. */
__declspec(noinline) void pharaoh_active_nonherd_formations_with_kind_change_morale(
    PharaohNativeLegionRecord *formations, int16_t delta)
{
    formations_change_morale_by_kind(formations, delta, 1u);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B7C40. */
__declspec(noinline) void pharaoh_active_nonherd_formations_without_kind_change_morale(
    PharaohNativeLegionRecord *formations, int16_t delta)
{
    formations_change_morale_by_kind(formations, delta, 0u);
}

/* Complete C translation of Pharaoh.exe 0x004B79F0 over formation records 1..49. */
void pharaoh_formation_update_monthly_morale_deployed(PharaohNativeLegionRecord *formations)
{
    for (int32_t formation_id = 1; formation_id <= PHARAOH_NATIVE_LEGION_COUNT; ++formation_id) {
        PharaohNativeLegionRecord *formation = &formations[formation_id];
        int16_t ally, enemy;
        if (formation->state != FormationStateInUse || formation->herd_kind != 0u)
            continue;
        if (formation->kind == 0u) {
            ally = 10; enemy = -10;
        } else {
            if (formation->deployment_blocked != 0u || formation->deployment_status >= 0)
                continue;
            ally = -10; enemy = 10;
        }
        if (formation->months_deployed <= 20 && formation->months_low_morale == 0u &&
            formation->months_very_low_morale == 0u) {
            pharaoh_active_nonherd_formations_with_kind_change_morale(formations, ally);
            pharaoh_active_nonherd_formations_without_kind_change_morale(formations, enemy);
        }
        if (formation->months_deployed <= 10)
            ++formation->months_very_low_morale;
        else if (formation->months_deployed <= 20)
            ++formation->months_low_morale;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004B8B20. The first
 * element is native formation record 1; only the six player legions update.
 * The counts are the current player's 0x00EA5EA4 (enemies), 0x00EA5C9C and
 * 0x00EA5F98 (rioters, attacking natives) and the global 0x00D0563C. */
void pharaoh_formation_legion_update(
    PharaohNativeLegionRecord legions[6],
    PharaohWalkerQueryRecord *walkers, int16_t *slot_walkers,
    int32_t enemies, int32_t rioters, int32_t attacking_natives,
    int32_t enemy_formations)
{
    for (int32_t legion_id = 0; legion_id < 6; ++legion_id) {
        PharaohNativeLegionRecord *const legion = &legions[legion_id];
        if (legion->state != FormationStateInUse || legion->kind == 0u) continue;

        if (legion->cursed_by_seth != 0) --legion->cursed_by_seth;
        if (legion->missile_fired != 0) --legion->missile_fired;
        if (legion->missile_attack_timeout != 0)
            --legion->missile_attack_timeout;
        if (legion->recent_fight != 0) --legion->recent_fight;

        if (enemies < 1) {
            legion->recent_fight = 0;
            legion->missile_attack_timeout = 0;
            legion->missile_fired = 0;
        }
        for (int32_t member = 0; member < PHARAOH_LEGION_WALKER_COUNT;
             ++member) {
            if (walkers[legion->member_ids[member]].action_state == WalkerActionFighting)
                legion->recent_fight = 6;
        }

        if (legion->months_very_low_morale == 0u &&
            legion->months_low_morale == 0u) {
            if (legion->movement_mode != FormationLayoutMopUp) continue;
            if (rioters + attacking_natives + enemy_formations < 1) {
                legion->movement_mode = legion->previous_movement_mode;
                continue;
            }
            for (int32_t member = 0; member < PHARAOH_LEGION_WALKER_COUNT;
                 ++member) {
                const int32_t walker_id = legion->member_ids[member];
                if (walker_id > 0 && walkers[walker_id].action_state != WalkerActionFighting &&
                    walkers[walker_id].action_state != WalkerActionDying) {
                    walkers[walker_id].action_state = SoldierActionMoppingUp;
                }
            }
        } else {
            for (int32_t member = 0; member < PHARAOH_LEGION_WALKER_COUNT;
                 ++member) {
                const int32_t walker_id = legion->member_ids[member];
                const uint8_t action = walkers[walker_id].action_state;
                if (action != WalkerActionFighting && action != WalkerActionDying &&
                    action != SoldierActionRetreating) {
                    walkers[walker_id].action_state = SoldierActionRetreating;
                    pharaoh_walker_detach_slot_link(
                        walkers, slot_walkers, walker_id);
                }
            }
        }
    }
}

static volatile uint8_t *order_walker_field(
    const PharaohLegionOrderWalkerFields *v,uint32_t id,size_t offset)
{
    return (volatile uint8_t *)(uintptr_t)((uintptr_t)v->base+
        (uint32_t)(id*(uint32_t)v->stride)+(uint32_t)offset);
}

/* One existing00406720 algorithm, now shared by concrete borrowed layouts.
 * Native WORD/BYTE/DWORD publications and the cached/current walker phases
 * follow the complete MenuGroupSelection C; no second order algorithm exists. */
void pharaoh_legion_order_button_borrowed(const PharaohLegionOrderBorrowedState *s)
{
    const PharaohLegionOrderFormationFields *const f=&s->formation;
    const PharaohLegionOrderWalkerFields *const w=&s->walkers;
    if(*f->availability>=0 || *s->command_locked!=0)return;
    uint32_t mode=*s->button_parameter;
    int16_t order;
    if(mode==3){order=*f->order;if(order!=6)*f->previous_order=order;}
    if(*f->kind==WalkerTypeCharioteer &&
        *order_walker_field(w,(uint32_t)(int32_t)f->walkers[0],w->action_state)==19 && mode!=1){
        uint32_t selected=*s->current_walker_id;
        for(uint32_t i=0;i<PHARAOH_LEGION_WALKER_COUNT;++i){
            const int32_t id=f->walkers[i];if(id==0)break;
            const uint32_t index=(uint32_t)id;
            if(*order_walker_field(w,index,w->action_state)==4 ||
                *f->disabled!=0 || *f->order_mode>1)continue;
            if(*f->order_mode==1){
                if(s->formation_id!=0)
                    formation_morale_apply(*f->kind,*f->has_military_training,*f->subtype,f->morale,10);
                selected=*s->current_walker_id;
            }
            *order_walker_field(w,index,w->state)=0;
            *(volatile uint32_t *)order_walker_field(w,index,w->route)=0;
            *(volatile int32_t *)order_walker_field(w,index,w->target_x)=
                *(volatile int16_t *)order_walker_field(w,index,w->x);
            *(volatile int32_t *)order_walker_field(w,index,w->target_y)=
                *(volatile int16_t *)order_walker_field(w,index,w->y);
            *order_walker_field(w,index,w->action_state)=12;
            *order_walker_field(w,selected,w->animation_frame)=0;
            mode=*s->button_parameter;
        }
    }
    switch(mode){
    case 0:*f->order=*f->alternate_order!=0?2:1;(void)pharaoh_native_return_zero_0047d350();break;
    case 1:
        if(*f->kind==WalkerTypeCharioteer){
            if(*f->move_order_active==0){order=*f->order;if(order!=0)*f->resume_order=order;*f->order=0;}
        }else *f->order=*f->alternate_order!=0?4:3;
        (void)pharaoh_native_return_zero_0047d350();break;
    case 2:*f->order=15;(void)pharaoh_native_return_zero_0047d350();break;
    case 3:*f->order=6;(void)pharaoh_native_return_zero_0047d350();break;
    default:break;
    }
    *s->active_formation_id=s->formation_id;order=*f->order;
    if(order==6){*f->task=UINT32_MAX;*s->sidebar_update_code=1;*s->redraw_requested=1;return;}
    if(order==0){*f->task=UINT32_MAX;*s->sidebar_update_code=0x49;*s->redraw_requested=1;return;}
    if(*f->move_order_active!=0){*s->sidebar_update_code=9;if(*s->button_parameter!=1)*s->sidebar_update_code=0x1e;}
    else *s->sidebar_update_code=0x1e;
    *s->redraw_requested=1;*f->task=UINT32_MAX;
}

static PharaohLegionOrderBorrowedState normalized_order_state(
    PharaohLegionOrderState *state,uint32_t formation)
{
    PharaohLegionOrderFormation *const f=&state->formations[formation];
    const PharaohLegionOrderBorrowedState borrowed={
        formation,
        {&f->kind,f->walkers,&f->has_military_training,&f->order,&f->morale,&f->previous_order,
            &f->resume_order,&f->move_order_active,&f->availability,&f->order_mode,&f->subtype,
            &f->disabled,&f->alternate_order,&f->task},
        {(uint8_t *)(void *)state->walkers,sizeof(*state->walkers),
            offsetof(PharaohLegionOrderWalker,state),offsetof(PharaohLegionOrderWalker,animation_frame),
            offsetof(PharaohLegionOrderWalker,x),offsetof(PharaohLegionOrderWalker,y),
            offsetof(PharaohLegionOrderWalker,action_state),offsetof(PharaohLegionOrderWalker,route),
            offsetof(PharaohLegionOrderWalker,target_x),offsetof(PharaohLegionOrderWalker,target_y)},
        &state->button_parameter,&state->current_walker_id,&state->active_formation_id,
        &state->command_locked,&state->sidebar_update_code,&state->redraw_requested};
    return borrowed;
}

void pharaoh_legion_order_button(PharaohLegionOrderState *state)
{
    const PharaohLegionOrderBorrowedState borrowed=
        normalized_order_state(state,state->selected_formation_id);
    pharaoh_legion_order_button_borrowed(&borrowed);
}

/* One existing00407110 algorithm shared by normalized and actual fields. */
void pharaoh_legion_order_toggle_borrowed(const PharaohLegionToggleBorrowedState *state)
{
    if (*state->command_locked != 0u) return;
    *state->alternate_order = (uint8_t)(1u - *state->alternate_order);
    switch (*state->chosen_order) {
        case 1:
        case 2:
            *state->button_parameter = 0;
            break;
        case 3:
        case 4:
            *state->button_parameter = 1;
            break;
        case 15:
            *state->button_parameter = 2;
            break;
        default:
            break;
    }
    if (*state->secondary_button_parameter == 1u) {
        *state->selected_formation_id = state->previous_formation_id;
        pharaoh_legion_order_button_borrowed(state->previous_button);
    }
}

/* Complete C translation of Pharaoh.exe 0x00407110; logical model API kept. */
void pharaoh_legion_order_toggle(PharaohLegionOrderState *state)
{
    const uint32_t previous=state->active_formation_id,current=state->selected_formation_id;
    const uint32_t chosen=previous==0u||previous!=current?current:previous;
    if(state->command_locked!=0u)return;
    PharaohLegionOrderFormation *const f=&state->formations[chosen];
    PharaohLegionOrderBorrowedState previous_button;
    const PharaohLegionOrderBorrowedState *previous_fields=NULL;
    if(state->command_locked==0u&&state->secondary_button_parameter==1u) {
        previous_button=normalized_order_state(state,previous);
        previous_fields=&previous_button;
    }
    const PharaohLegionToggleBorrowedState borrowed={previous,&state->command_locked,
        &f->alternate_order,&f->order,&state->button_parameter,&state->selected_formation_id,
        &state->secondary_button_parameter,previous_fields};
    pharaoh_legion_order_toggle_borrowed(&borrowed);
}

/* Complete C translation of Pharaoh.exe 0x004B8080. */
void pharaoh_legions_set_max_walkers(PharaohNativeLegionRecord *legions)
{
    int32_t index;
    for (index = 0; index < PHARAOH_NATIVE_LEGION_COUNT; ++index) {
        PharaohNativeLegionRecord *legion = &legions[index];
        if (legion->state == FormationStateInUse && legion->kind != 0u)
            legion->maximum_walkers = 16u;
    }
}
