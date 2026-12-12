#include "pharaoh/building/record_leaf_queries.h"
#include "pharaoh/walker/walker_action_ids.h"
#include <string.h>
#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

/* 0x004C5300 */
void pharaoh_building_update_kingdom_group(const PharaohBuildingKingdomBindings *c)
{
    const PharaohScenarioPlayerRuntime *player = &c->players[*c->current_player];
    if (player->temple_complex_enabled == 0) return;
    if (pharaoh_building_group_index(c->types,
        player->temple_complex_building_id)==1)
        pharaoh_city_ratings_change_kingdom(c->kingdom_rating,1);
}

/* 0x004A4340 */
uint8_t pharaoh_walker_enqueue_for_building(const PharaohWalkerQueueBindings *c,int32_t walker_id,int32_t building_id)
{
    uint8_t queue = c->buildings[building_id].queue_id;
    if (queue == 0) return 0;
    if (((const PharaohWalkerQueryRecord *)(const void *)c->walkers)[walker_id].action_state == WalkerActionDying) return 0;
    pharaoh_dynamic_queue_push_thunk(&c->queues[queue].queue,walker_id,c->memory);
    return 1;
}

/* 0x004CA6D0 */
void pharaoh_building_select_value_caption(const PharaohBuildingCaptionBindings *c,int32_t building_id)
{
    const PharaohBuildingTypeRecord *b = (const PharaohBuildingTypeRecord *)(const void *)c->buildings+building_id;
    int32_t entry=0x7f;
    if (b->house_size!=0) {
        int32_t value=b->house_plague_risk;
        if (value>=850) entry=0x83;
        else if (value>=600) entry=0x82;
        else if (value>=450) entry=0x81;
        else if (value>=10) entry=0x80;
    }
    pharaoh_text_select(c->text,0x42,entry);
}

/* 0x004C58D0 */
uint8_t pharaoh_building_file_transfer_record(const PharaohBuildingFileBindings *c,void *record,const char *path)
{
    void *stream = c->open(path,c->mode);
    if (stream == 0) return 0;
    uint32_t result=c->transfer(record,0x1db0,1,stream);
    (void)c->close(stream);
    return (uint8_t)(result==1);
}
