#include "building/HouseHealth.h"
#include "core/X87Numeric.h"

static uint32_t DistanceTo(const BuildingTypeRecord *b,int32_t x,int32_t y)
{
    const uint32_t dx=(uint32_t)(int32_t)b->x-(uint32_t)x;
    const uint32_t dy=(uint32_t)(int32_t)b->y-(uint32_t)y;
    return (uint32_t)X87SqrtTruncateI32((int32_t)(dx*dx+dy*dy));
}

/* Completed prior BuildingQualityUpdate C, native004E7F00. */
void HouseUpdateHealth(HouseHealthContext *c,
    int32_t building,uint32_t recalculate)
{
    uint32_t player=*c->currentPlayer,water,road,bonus=16,divisor=1,value;
    BuildingTypeRecord *const b=&c->buildings[building];
    RandomGeneratorAdvance(&c->random);
    value=(uint32_t)b->housePlagueRisk+(uint32_t)c->houseModels[b->subtype].diseaseRisk+
        (50u-(uint32_t)c->players[player].healthRating)*2u;
    b->housePlagueRisk=(int32_t)value;
    if ((int32_t)value<0) b->housePlagueRisk=0;
    if (b->housePlagueRisk>1000) b->housePlagueRisk=1000;
    if ((uint8_t)recalculate) {
        int32_t x,y,radius=c->search.width;
        if (c->search.height>radius) radius=c->search.height;
        water=MapRingActorSearch(&c->search,b->x,b->y,0,0,0x40000,
            &x,&y,radius,0)?DistanceTo(b,x,y):(uint32_t)radius;
        road=MapRingActorSearch(&c->search,b->x,b->y,0,0,4,
            &x,&y,radius,0)?DistanceTo(b,x,y):(uint32_t)radius;
        player=*c->currentPlayer;
        b->healthDistance4=(int32_t)road;b->healthDistance40000=(int32_t)water;
    } else {
        water=(uint32_t)b->healthDistance40000;road=(uint32_t)b->healthDistance4;
    }
    if (*c->difficulty==0) road=1;
    else if (*c->difficulty==2) {bonus=8;divisor=2;}
    value=(uint32_t)c->houseModels[b->subtype].malariaRisk-
        (uint32_t)c->players[player].healthRating+(55u-water)*2u-road+bonus;
    value=(uint32_t)b->houseMalariaRisk+(uint32_t)((int32_t)value/(int32_t)divisor);
    b->houseMalariaRisk=(int32_t)value;
    if ((int32_t)value<0) b->houseMalariaRisk=0;
    if (b->houseMalariaRisk>1000) b->houseMalariaRisk=1000;
}
