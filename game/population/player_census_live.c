#include "pharaoh/population/player_census_live.h"
#include "pharaoh/core/percentage_scale.h"
#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"
static int32_t add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
_Static_assert(offsetof(PharaohBuildingTypeRecord,native_e4)==0xe4,"native E4");
_Static_assert(offsetof(PharaohBuildingTypeRecord,house_population)==0x1c,"native population");
/* 0x004E91E0 */
void pharaoh_population_add_displaced_to_census(const PharaohPlayerCensusLive *c,int32_t player,int32_t people)
{
    PharaohScenarioPlayerRuntime *p=&c->players[player];
    p->displaced_population=sub(p->displaced_population,people);
    pharaoh_population_add_to_census(c->people_at_age[player],people,c->random_pool,*c->random_pool_index);
    p->population=0;
    int32_t total=0;
    for(size_t i=0;i<100;++i) {
        total=add(p->population,p->people_at_age[i]);
        p->population=total;
    }
    if(total>p->highest_population) p->highest_population=total;
}
/* 0x004E8EC0: sentiment penalty by the share of the population in huts */
int32_t pharaoh_population_ratio_penalty(const PharaohPlayerCensusLive *c)
{
    const PharaohScenarioPlayerRuntime *p=&c->players[*c->current_player];
    int32_t pct=pharaoh_scale_value_to_percent(p->population_in_huts,p->population).value;
    p=&c->players[*c->current_player];
    if(p->population_in_fine_housing>0) {
        if(pct>56) return 0;
        if(pct>=40) return -3;
        if(pct>=26) return -4;
        return (pct>=10)-6;
    }
    if(p->population_in_residences>0) {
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
    const PharaohScenarioPlayerRuntime *p=&c->players[*c->current_player];
    int32_t adjustment=sub(80,p->happiness)/5, extra=0;
    if(p->temple_complex_enabled!=0 && pharaoh_building_group_index(c->buildings,p->temple_complex_building_id)==1) {
        p=&c->players[*c->current_player];
        if(pharaoh_temple_upgrade_present(c->buildings,p->temple_complex_building_id,1)) extra=-2;
    }
    for(int32_t i=1;i<PHARAOH_BUILDING_RECORD_COUNT;++i) {
        PharaohBuildingTypeRecord *b=&c->buildings[i];
        if(b->state!=BuildingStateInUse || !b->house_size || !b->house_population) continue;
        b->native_e4=add(b->native_e4,add(extra,adjustment));
        if(b->native_e4<0) b->native_e4=0;
        if(b->native_e4>1000) b->native_e4=1000;
    }
}
