#include "religion/GodIds.h"
#include "map/TerrainFlags.h"
#include "map/VegetationGrowthLive.h"
#include "building/BuildingTypeIds.h"
#include "core/PercentageAdjust.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
_Static_assert(sizeof(BuildingRecord)==0x108,"building stride");
_Static_assert(offsetof(BuildingRecord,roadAccessX)==0x26 && offsetof(BuildingRecord,numWorkers)==0x40,"building offsets");
_Static_assert(offsetof(RandomGeneratorValues,seed1)==0x20,"random state offset");
static const CityRecord *Player(const VegetationGrowthLive*c){return c->players+*c->currentPlayer;}
static uint32_t Shift(uint32_t v){return (v>>1)|(((v^(v>>4))&1u)<<30);}
static uint32_t Roll(const VegetationGrowthLive*c){
    RandomGeneratorValues*v=c->rng.values;
    int32_t i=*c->rng.poolIndex;c->rng.pool[i]=v->random1_7Bit;
    *c->rng.poolIndex=(int32_t)((uint32_t)i+1u);if(*c->rng.poolIndex>=100)*c->rng.poolIndex=0;
    uint32_t a=v->seed1,b=v->seed2;for(int n=0;n<31;n++){a=Shift(a);b=Shift(b);}
    v->seed1=a;v->random1_3Bit=a&7;v->seed2=b;v->random2_15Bit=b&0x7fff;
    v->random2_3Bit=b&7;v->random1_15Bit=a&0x7fff;v->random2_7Bit=b&0x7f;v->random1_7Bit=a&0x7f;
    return (a&0x7fff)%10;
}
static void Search(const VegetationGrowthLive*c,int32_t front,int32_t back){
    for(int32_t id=1;id<=*c->highestBuilding;id++){
        const BuildingRecord*b=c->buildings+id;
        if(b->state!=BuildingStateInUse||b->numWorkers==0)continue;
        if(b->buildingType==WoodCutter&&!*c->waterFound){
            if(c->route(c->user,b->roadAccessX,b->roadAccessY,c->candidateTiles,front))*c->waterFound=1;
        }else if(b->buildingType==ReedGatherer&&!*c->landFound){
            /* Native passes the decremented index, not the first populated slot. */
            if(c->route(c->user,b->roadAccessX,b->roadAccessY,c->candidateTiles+back,3999-back))*c->landFound=1;
        }
    }
}
void MapVegetationGrowLive(const VegetationGrowthLive*c){
    const CityRecord*p=Player(c);int32_t front=0,back=3999,percent=100;
    *c->waterFound=0;*c->waterPresent=0;*c->landFound=0;*c->landPresent=0;
    if(p->templeComplexPlaced!=0&&BuildingGroupIndex(c->buildings,p->templeComplexBuildingId)==Osiris){
        if(TempleUpgradePresent(c->buildings,Player(c)->templeComplexBuildingId,2))percent=125;
    }
    for(int32_t row=0;row<*c->rowCount;row++){
        int32_t tile=c->rowTile[row],n=c->rowEnd[row]-c->rowBegin[row];
        for(int32_t j=0;j<n;j++,tile++){
            uint32_t t=c->terrain[tile];int water=(t&TerrainFlagTree)!=0;
            if(water||(t&TerrainFlagMarshland)){
                if(c->growth[tile]==255){if(water){if(!*c->waterFound)c->candidateTiles[front++]=tile;}
                    else if(!*c->landFound)c->candidateTiles[back--]=tile;
                }else{
                    uint32_t r=Roll(c);int32_t value=(int32_t)(r+(uint32_t)(water?*c->waterBase:*c->landBase)+(uint32_t)(water?*c->waterExtra:*c->landExtra));
                    int32_t delta=AdjustByPercentage(value,percent);
                    c->growth[tile]=(uint8_t)(c->growth[tile]+(uint8_t)delta);
                    c->setImage(c->user,tile);
                }
                if(water)*c->waterPresent=1;else *c->landPresent=1;
            }
            if(front==back){Search(c,front,back);front=0;back=3999;}
        }
    }
    if(front!=0||back<3999)Search(c,front,back);
}

void VegetationSearchStaticInit(const VegetationSearchGlobals *g)
{
    *g->landBase = 25;
    *g->waterBase = 35;
    *g->landExtra = 0;
    *g->waterExtra = 0;
    *g->waterFound = 0;
    *g->landFound = 0;
    *g->waterPresent = 0;
    *g->landPresent = 0;
}
