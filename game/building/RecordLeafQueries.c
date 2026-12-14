#include "building/RecordLeafQueries.h"
#include "walker/WalkerActionIds.h"
#include <string.h>
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

/* 0x004C5300 */
void BuildingUpdateKingdomGroup(const BuildingKingdomBindings *c)
{
    const ScenarioPlayerRuntime *player = &c->players[*c->currentPlayer];
    if (player->templeComplexEnabled == 0) return;
    if (BuildingGroupIndex(c->types,
        player->templeComplexBuildingId)==1)
        CityRatingsChangeKingdom(c->kingdomRating,1);
}

/* 0x004A4340 */
uint8_t WalkerEnqueueForBuilding(const WalkerQueueBindings *c,int32_t walkerId,int32_t buildingId)
{
    uint8_t queue = c->buildings[buildingId].queueId;
    if (queue == 0) return 0;
    if (((const WalkerQueryRecord *)(const void *)c->walkers)[walkerId].actionState == WalkerActionDying) return 0;
    DynamicQueuePushThunk(&c->queues[queue].queue,walkerId,c->memory);
    return 1;
}

/* 0x004CA6D0 */
void BuildingSelectValueCaption(const BuildingCaptionBindings *c,int32_t buildingId)
{
    const BuildingTypeRecord *b = (const BuildingTypeRecord *)(const void *)c->buildings+buildingId;
    int32_t entry=0x7f;
    if (b->houseSize!=0) {
        int32_t value=b->housePlagueRisk;
        if (value>=850) entry=0x83;
        else if (value>=600) entry=0x82;
        else if (value>=450) entry=0x81;
        else if (value>=10) entry=0x80;
    }
    TextSelect(c->text,0x42,entry);
}

/* 0x004C58D0 */
uint8_t BuildingFileTransferRecord(const BuildingFileBindings *c,void *record,const char *path)
{
    void *stream = c->open(path,c->mode);
    if (stream == 0) return 0;
    uint32_t result=c->transfer(record,0x1db0,1,stream);
    (void)c->close(stream);
    return (uint8_t)(result==1);
}
