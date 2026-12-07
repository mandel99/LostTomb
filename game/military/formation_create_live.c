#include "pharaoh/military/formation_create_live.h"
#include <stddef.h>
_Static_assert(sizeof(PharaohFormationTotalsRecord)==0x90,"formation stride");
_Static_assert(offsetof(PharaohFormationTotalsRecord,assignment_cursor)==0x42,"formation active legion flag");
static void put16(PharaohFormationTotalsRecord *r,uint32_t offset,uint16_t value){uint8_t *p=(uint8_t *)r+offset;p[0]=(uint8_t)value;p[1]=(uint8_t)(value>>8);}
int32_t pharaoh_formation_create_legion_live(const PharaohFormationCreateLive *c,int32_t building){
    pharaoh_formation_calculate_legion_totals(c->formations,c->walkers,c->legion_count,c->last_legion_id,c->kind13_count);
    uint8_t used[8]={0};
    const uint32_t *const reserved[3]={c->reserved_legion_id_0,c->reserved_legion_id_1,c->reserved_legion_id_2};
    for(int32_t i=0;i<3;++i){uint8_t slot=(uint8_t)*reserved[i];if(slot<8)used[slot]=1;}
    for(int32_t i=0;i<50;++i){const PharaohFormationTotalsRecord *f=c->formations+i;if(f->state&&f->assignment_cursor==1)used[f->legion_id]=1;}
    uint8_t slot=0;while(slot<8&&used[slot])++slot;if(slot==8)slot=0;
    for(int32_t i=1;i<50;++i){
        PharaohFormationTotalsRecord *f=c->formations+i;if(f->state)continue;
        const PharaohBuildingTypeRecord *b=c->buildings+building;
        f->state=1;f->assignment_cursor=1;f->reserved_01=(uint8_t)*c->current_player;
        f->kind=b->subtype;put16(f,6,(uint16_t)building);
        f->movement_mode=1;f->field_2c=50;f->reserved_03=1;
        put16(f,0x82,0xffff);((uint8_t *)f)[0x77]=0;f->legion_id=slot;
        uint16_t x=(uint16_t)(b->x+3),y=(uint16_t)(b->y-1);
        put16(f,0x2e,x);put16(f,0x30,y);put16(f,0x32,x);put16(f,0x34,y);put16(f,0x36,x);put16(f,0x38,y);
        put16(f,0x80,0);put16(f,0x7e,0);
        int32_t w=pharaoh_walker_create(c->create,b->player,14,0,0,0);
        put16(f,0x40,(uint16_t)w);int32_t last=*c->highest_formation_id;
        c->walkers[w].building_id=(int16_t)building;c->walkers[w].formation_id_60=(int16_t)i;
        *c->legion_count=(int32_t)((uint32_t)*c->legion_count+1u);if(i>last)*c->highest_formation_id=i;return i;
    }
    return 0;
}
