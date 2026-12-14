#include "military/FormationCreateLive.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include "military/ArmyUpdate.h"
#include "military/FormationIds.h"
#include "walker/WalkerMotionIds.h"
_Static_assert(sizeof(ArmyFormation)==sizeof(FormationTotalsRecord),"one native formation record");
_Static_assert(sizeof(FormationTotalsRecord)==0x90,"formation stride");
_Static_assert(offsetof(FormationTotalsRecord,assignmentCursor)==0x42,"formation active legion flag");
int32_t FormationCreateLegionLive(const FormationCreateLive *c,int32_t building){
    FormationCalculateLegionTotals(c->formations,c->walkers,c->legionCount,c->lastLegionId,c->kind13Count);
    uint8_t used[8]={0};
    const uint32_t *const reserved[3]={c->reservedLegionId0,c->reservedLegionId1,c->reservedLegionId2};
    for(int32_t i=0;i<3;++i){uint8_t slot=(uint8_t)*reserved[i];if(slot<8)used[slot]=1;}
    for(int32_t i=0;i<50;++i){const FormationTotalsRecord *f=c->formations+i;if(f->state&&f->assignmentCursor==1)used[f->legionId]=1;}
    uint8_t slot=0;while(slot<8&&used[slot])++slot;if(slot==8)slot=0;
    for(int32_t i=1;i<50;++i){
        FormationTotalsRecord *f=c->formations+i;if(f->state)continue;
        ArmyFormation *army=(ArmyFormation *)(void *)f;
        const BuildingTypeRecord *b=c->buildings+building;
        f->state=1;f->assignmentCursor=1;f->owner=(uint8_t)*c->currentPlayer;
        f->kind=b->subtype;army->buildingId=(int16_t)building;
        f->movementMode=FormationLayoutTightLine;f->morale=50;f->deploymentBlocked=1;
        army->minimapStatus=-1;army->layoutToggled=0;f->legionId=slot;
        uint16_t x=(uint16_t)(b->x+3),y=(uint16_t)(b->y-1);
        army->x=(int16_t)x;army->y=(int16_t)y;army->orderX=(int16_t)x;army->orderY=(int16_t)y;army->homeX=(int16_t)x;army->homeY=(int16_t)y;
        army->moveOrderTicks=0;army->moveOrderActive=0;
        int32_t w=WalkerCreate(c->create,b->player,StandardBearer,0,0,WalkerDirectionTop);
        army->standardWalkerId=(int16_t)w;int32_t last=*c->highestFormationId;
        c->walkers[w].buildingId=(int16_t)building;c->walkers[w].formationIndex=(int16_t)i;
        *c->legionCount=(int32_t)((uint32_t)*c->legionCount+1u);if(i>last)*c->highestFormationId=i;return i;
    }
    return 0;
}
