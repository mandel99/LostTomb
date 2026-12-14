#include "walker/ProjectileCreate.h"
#include "walker/CrossCountrySetup.h"
#include "core/ProjectileAngle.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerMotionIds.h"

_Static_assert(offsetof(WalkerQueryRecord,missileDamage)==0x1c,"projectile damage");
_Static_assert(offsetof(WalkerQueryRecord,ownerWalkerId)==0x5a,"projectile owner alias");

/* Whole parent reused from old game/Walkers/Combat/Targeting.c. */
int32_t WalkerProjectileCreate(ProjectileCreateContext *c,
    int32_t owner,int32_t x,int32_t y,int32_t targetX,int32_t targetY,int32_t kind)
{
    const int32_t id=WalkerCreate(c->walkerCreate,
        (uint8_t)*c->currentPlayer,kind,x,y,WalkerDirectionTop);
    WalkerQueryRecord *projectile;
    if(id==0)return 0;
    WalkerCombatSound(c->sound,owner);
    projectile=&c->walkerCreate->walkers[id];
    projectile->missileDamage=kind==Bolt?60:10;
    projectile->ownerWalkerId=(int16_t)owner;
    projectile->destinationX=(int16_t)targetX;
    projectile->destinationY=(int16_t)targetY;
    WalkerCrossCountrySetup(projectile,
        projectile->crossCountryX,projectile->crossCountryY,
        projectile->destinationX*15,projectile->destinationY*15,1);
    projectile->direction=ProjectileAngle(
        projectile->x,projectile->y,projectile->destinationX,projectile->destinationY,c->math);
    return id;
}
