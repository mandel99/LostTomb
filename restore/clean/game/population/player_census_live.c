#include "pharaoh/population/player_census_live.h"
#include "pharaoh/core/percentage_scale.h"
#include <string.h>
#include <stddef.h>
static int32_t rd32(const uint8_t *p,size_t off) { int32_t v; memcpy(&v,p+off,4); return v; }
static int16_t rd16(const uint8_t *p,size_t off) { int16_t v; memcpy(&v,p+off,2); return v; }
static void wr32(uint8_t *p,size_t off,int32_t v) { memcpy(p+off,&v,4); }
static int32_t add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
_Static_assert(offsetof(PharaohBuildingTypeRecord,native_e4)==0xe4,"native E4");
_Static_assert(offsetof(PharaohBuildingTypeRecord,house_population)==0x1c,"native population");
/* 0x004E91E0 */
void pharaoh_population_add_displaced_to_census(const PharaohPlayerCensusLive *c,int32_t player,int32_t people)
{
    uint8_t *p=c->players[player].bytes;
    wr32(p,0x26f8,sub(rd32(p,0x26f8),people));
    pharaoh_population_add_to_census(c->people_at_age[player],people,c->random_pool,*c->random_pool_index);
    wr32(p,0x24,0);
    int32_t total=0;
    for(size_t i=0;i<100;++i) {
        total=add(rd32(p,0x24),rd16(p,0x25c4+2*i));
        wr32(p,0x24,total);
    }
    if(total>rd32(p,0x469c)) wr32(p,0x469c,total);
}
/* 0x004E8EC0 */
int32_t pharaoh_population_ratio_penalty(const PharaohPlayerCensusLive *c)
{
    const uint8_t *p=c->players[*c->current_player].bytes;
    int32_t pct=pharaoh_scale_value_to_percent(rd32(p,0x463c),rd32(p,0x24)).value;
    p=c->players[*c->current_player].bytes;
    if(rd32(p,0x270c)>0) {
        if(pct>56) return 0;
        if(pct>=40) return -3;
        if(pct>=26) return -4;
        return (pct>=10)-6;
    }
    if(rd32(p,0x4640)>0) {
        if(pct>56) return 0;
        if(pct>=40) return -2;
        if(pct>=26) return -3;
        return (pct>=10)-5;
    }
    if(pct>=40) return 0;
    if(pct>=26) return -1;
    return (pct>=10)-3;
}
/* 0x004E8DB0 */
void pharaoh_population_update_house_native_e4(const PharaohPlayerCensusLive *c)
{
    const uint8_t *p=c->players[*c->current_player].bytes;
    int32_t adjustment=sub(80,rd32(p,0x10))/5, extra=0;
    if(rd16(p,0x4478)!=0 && pharaoh_building_group_index(c->buildings,rd32(p,0x472c))==1) {
        p=c->players[*c->current_player].bytes;
        if(pharaoh_temple_upgrade_present(c->buildings,rd32(p,0x472c),1)) extra=-2;
    }
    for(int32_t i=1;i<PHARAOH_BUILDING_RECORD_COUNT;++i) {
        PharaohBuildingTypeRecord *b=&c->buildings[i];
        if(b->state!=1 || !b->house_size || !b->house_population) continue;
        b->native_e4=add(b->native_e4,add(extra,adjustment));
        if(b->native_e4<0) b->native_e4=0;
        if(b->native_e4>1000) b->native_e4=1000;
    }
}
