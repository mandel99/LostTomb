#include "military/ConstructionAlert.h"
#include "map/TerrainQueries.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"

static uint32_t AlertDelta(int32_t a,int32_t b)
{
    return a>b ? (uint32_t)a-(uint32_t)b : (uint32_t)b-(uint32_t)a;
}

void ConstructionAlertFormations(
    const ConstructionAlertContext *c,int32_t x,int32_t y)
{
    for(uint32_t index=1;index<50;++index){
        FormationRecord *formation=&c->formations[index];
        if(formation->state!=FormationStateInUse || formation->isLegion!=0 ||
            formation->herdKind==0 || formation->memberCount==0)continue;
        int32_t gx=formation->x,gy=formation->y;
        const uint32_t dx=AlertDelta(x,gx);
        *c->distanceX=dx;
        const uint32_t dy=AlertDelta(y,gy);
        *c->distanceY=dy;
        const uint32_t distance=(int32_t)dx>=(int32_t)dy ? dx : dy;
        if((int32_t)distance>6)continue;
        formation->alertTicks=50;
        gy=formation->y;gx=formation->x;
        formation->herdMoveDirection=(uint8_t)MapGeneralDirection(x,y,gx,gy);
    }
}
