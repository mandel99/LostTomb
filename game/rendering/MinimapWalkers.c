#include "rendering/MinimapWalkers.h"
#include "walker/WalkerActionIds.h"
#include "rendering/OverlayIds.h"
#include "building/TypeQueries.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>

_Static_assert(offsetof(WalkerQueryRecord,herdTargetId60)==0x60 &&
    offsetof(WalkerQueryRecord,actionState)==0x38,"native aliased classifier fields");

/* Unit00580 reused. Native0043EE10 defines full EAX0..3: the Ghidra bool
 * prototype loses cases2/3 and is not the result contract. WORD+60 is a
 * signed formation index in this path, despite its other overlay name. */
int32_t MinimapWalkerLandKind(const MinimapWalkers *c,int32_t id)
{
    while(id!=0) {
        const WalkerQueryRecord *w=&c->walkers[id];
        const uint8_t type=w->type;
        if(type>=11 && type<=Charioteer) return c->formations[w->herdTargetId60].minimapStatus<0;
        if((type>=EnemyArcher && type<=KingdomSoldier) || type==BedouinInfantry || (type==IndigenousNative && w->actionState==IndigenousNativeActionGoingToAlert)) return 2;
        if((uint8_t)WalkerTypeIsDangerousAnimal(type)!=0) return 3;
        id=w->nextWalkerIdOnSameTile;
    }
    return 0;
}

/* Unit00578 reused, native0043E790. The overlay is reloaded after the
 * matching callback; it shares original state and may not be snapshotted. */
int32_t MinimapWalkerOtherKind(const MinimapWalkers *c,int32_t id)
{
    while(id!=0) {
        if(*c->overlay==OverlayHideCliffs) return 0;
        if(c->walkerMatchesOverlay(c->userData,id)!=0) return 1;
        if(*c->overlay==OverlayNone) {
            const uint8_t type=c->walkers[id].type;
            if(type==Protester || type==Criminal || type==TombRobber || type==Locust || type==Frog || type==Mummy) return 1;
        }
        id=c->walkers[id].nextWalkerIdOnSameTile;
    }
    return 0;
}

static int32_t Land(void *p,int32_t id) {return MinimapWalkerLandKind(p,id);}
static int32_t Ships(void *p,int32_t id)
{const MinimapWalkers *c=p;return MinimapWalkerShipKind(c->walkers,id);}
static int32_t Other(void *p,int32_t id) {return MinimapWalkerOtherKind(p,id);}
void MinimapBindWalkers(Minimap *m,MinimapWalkers *c)
{m->walkerLandKind=Land;m->walkerShipKind=Ships;m->walkerOtherKind=Other;m->walkerUserData=c;}
static void Pair(void *p,uint32_t color,int32_t x,int32_t y)
{GraphicsSetPixelPairRaw(p,x,y,color);}
void MinimapBindPixelPair(Minimap *m,GraphicsPrimitives *p)
{m->drawPair=Pair;m->pairUserData=p;}
