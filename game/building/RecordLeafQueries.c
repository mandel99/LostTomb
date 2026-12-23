#include "religion/GodIds.h"
#include "building/RecordLeafQueries.h"
#include "walker/WalkerActionIds.h"
#include <string.h>
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

/* 0x004C5300 */
void BuildingUpdateKingdomGroup(const BuildingKingdomBindings *c)
{
    const CityRecord *player = &c->players[*c->currentPlayer];
    if (player->templeComplexPlaced == 0) return;
    if (BuildingGroupIndex(c->types,
        player->templeComplexBuildingId)==Ra)
        CityRatingsChangeKingdom(c->kingdomRating,1);
}

/* 0x004A4340 */
uint8_t WalkerEnqueueForBuilding(const WalkerQueueBindings *c,int32_t walkerId,int32_t buildingId)
{
    uint8_t queue = c->buildings[buildingId].repairQueueId;
    if (queue == 0) return 0;
    if ((c->walkers)[walkerId].actionState == WalkerActionDying) return 0;
    DynamicQueuePushThunk(&c->queues[queue].queue,walkerId,c->memory);
    return 1;
}

/* Text group 66 lines 127..131: the plague risk of a house, none to high. */
enum { RiskCaptionTextGroup = 66, PlagueRiskNone = 0x7f, PlagueRiskLow,
    PlagueRiskSome, PlagueRiskMedium, PlagueRiskHigh };

/* 0x004CA6D0 */
void BuildingSelectValueCaption(const BuildingCaptionBindings *c,int32_t buildingId)
{
    const BuildingRecord *b = c->buildings+buildingId;
    int32_t entry=PlagueRiskNone;
    if (b->houseSize!=0) {
        int32_t value=b->housePlagueRisk;
        if (value>=850) entry=PlagueRiskHigh;
        else if (value>=600) entry=PlagueRiskMedium;
        else if (value>=450) entry=PlagueRiskSome;
        else if (value>=10) entry=PlagueRiskLow;
    }
    TextSelect(c->text,RiskCaptionTextGroup,entry);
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
