#include "walker/AnimalChoices.h"
#include "map/ReachabilityVariants.h"
#include "walker/WalkerActionIds.h"
int32_t AnimalFindCandidate(const AnimalCandidateContext *c,int32_t x,int32_t y,int32_t index,int32_t fromX,int32_t fromY,int8_t kind)
{
    const AnimalRoutingContext *r=c->routing;
    for(int32_t n=0;n<16;n++) {
        int32_t dx=(int32_t)((uint32_t)x+(uint32_t)c->offsets[index][0]);
        int32_t dy=(int32_t)((uint32_t)y+(uint32_t)c->offsets[index][1]);
        int32_t tile=(int32_t)((uint32_t)*r->gridOrigin+(uint32_t)dx+228u*(uint32_t)dy);
        uint32_t ok;
        uint8_t climate=*c->climate, amphibious;
        if(kind) amphibious=AnimalIsAmphibiousClimate((uint8_t)kind,climate,0,c->preyTable,c->predatorTable);
        else {
            amphibious=AnimalIsAmphibiousClimate(0,climate,*c->predatorKind,c->preyTable,c->predatorTable);
        }
        if(amphibious) {
            ok=MapReachableLandOpenTerrain(r,fromX,fromY,dx,dy);
            if(!ok)ok=MapReachableLandExtended(r,fromX,fromY,dx,dy);
        } else ok=MapRoutingAnimalCanTravel(r,fromX,fromY,dx,dy);
        if(ok&&c->occupied[tile]==0&&(uint8_t)EditorTerrainKindResult(r->terrainKind,r->terrain[tile],kind))return index;
        ++index;if(index>=16)index=0;
    }
    return -1;
}
void AnimalChooseAction(const AnimalActionContext *c,int32_t walkerId)
{
    int32_t weights[4];
    switch(c->walkers[walkerId].actionState) {
    case AnimalActionIdle:case PredatorActionChasing:weights[0]=50;weights[1]=50;weights[2]=0;weights[3]=0;break;
    case HerdAnimalActionGrazingAlt:weights[0]=75;weights[1]=5;weights[2]=20;weights[3]=0;break;
    case PredatorActionYawning:weights[0]=90;weights[1]=1;weights[2]=9;weights[3]=0;break;
    default:weights[0]=29;weights[1]=70;weights[2]=0;weights[3]=1;break;
    }
    const RandomGeneratorContext *r=c->random;
    RandomGeneratorValues *v=r->values;
    int32_t index=*r->poolIndex;
    r->pool[index]=v->random1_7Bit;
    *r->poolIndex=++index;if(index>=100)*r->poolIndex=0;
    uint32_t a=v->seed1,b=v->seed2;
    for(int i=0;i<31;i++) {
        a=(a>>1)|(((a^(a>>4))&1u)<<30);
        b=(b>>1)|(((b^(b>>4))&1u)<<30);
    }
    v->seed1=a;v->random1_3Bit=a&7u;
    v->seed2=b;v->random2_15Bit=b&0x7fffu;
    v->random1_15Bit=a&0x7fffu;v->random2_7Bit=b&127u;v->random2_3Bit=b&7u;
    int32_t roll=(int32_t)(v->random1_15Bit%100u);
    v->random1_7Bit=a&127u;
    int32_t sum=0,i=0;
    for(;i<4;i++){sum+=weights[i];if(roll<sum)break;}
    c->setAction(walkerId,c->actions[i]);
}
