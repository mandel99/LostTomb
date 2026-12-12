#include "pharaoh/military/formation_create_live.h"
#include "pharaoh/walker/walker_type_ids.h"
#include <stddef.h>
#include "pharaoh/military/army_update.h"
#include "pharaoh/military/formation_ids.h"
_Static_assert(sizeof(PharaohArmyFormation)==sizeof(PharaohFormationTotalsRecord),"one native formation record");
_Static_assert(sizeof(PharaohFormationTotalsRecord)==0x90,"formation stride");
_Static_assert(offsetof(PharaohFormationTotalsRecord,assignment_cursor)==0x42,"formation active legion flag");
int32_t pharaoh_formation_create_legion_live(const PharaohFormationCreateLive *c,int32_t building){
    pharaoh_formation_calculate_legion_totals(c->formations,c->walkers,c->legion_count,c->last_legion_id,c->kind13_count);
    uint8_t used[8]={0};
    const uint32_t *const reserved[3]={c->reserved_legion_id_0,c->reserved_legion_id_1,c->reserved_legion_id_2};
    for(int32_t i=0;i<3;++i){uint8_t slot=(uint8_t)*reserved[i];if(slot<8)used[slot]=1;}
    for(int32_t i=0;i<50;++i){const PharaohFormationTotalsRecord *f=c->formations+i;if(f->state&&f->assignment_cursor==1)used[f->legion_id]=1;}
    uint8_t slot=0;while(slot<8&&used[slot])++slot;if(slot==8)slot=0;
    for(int32_t i=1;i<50;++i){
        PharaohFormationTotalsRecord *f=c->formations+i;if(f->state)continue;
        PharaohArmyFormation *army=(PharaohArmyFormation *)(void *)f;
        const PharaohBuildingTypeRecord *b=c->buildings+building;
        f->state=1;f->assignment_cursor=1;f->reserved_01=(uint8_t)*c->current_player;
        f->kind=b->subtype;army->building_id=(int16_t)building;
        f->movement_mode=FormationLayoutTightLine;f->field_2c=50;f->reserved_03=1;
        army->minimap_status=-1;army->layout_toggled=0;f->legion_id=slot;
        uint16_t x=(uint16_t)(b->x+3),y=(uint16_t)(b->y-1);
        army->x=(int16_t)x;army->y=(int16_t)y;army->order_x=(int16_t)x;army->order_y=(int16_t)y;army->home_x=(int16_t)x;army->home_y=(int16_t)y;
        army->move_order_ticks=0;army->move_order_active=0;
        int32_t w=pharaoh_walker_create(c->create,b->player,WalkerTypeStandardBearer,0,0,0);
        army->standard_walker_id=(int16_t)w;int32_t last=*c->highest_formation_id;
        c->walkers[w].building_id=(int16_t)building;c->walkers[w].formation_id_60=(int16_t)i;
        *c->legion_count=(int32_t)((uint32_t)*c->legion_count+1u);if(i>last)*c->highest_formation_id=i;return i;
    }
    return 0;
}
