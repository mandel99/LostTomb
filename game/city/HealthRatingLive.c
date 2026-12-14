#include "city/HealthRatingLive.h"
#include "core/PercentageScale.h"
#include "core/PercentageAdjust.h"
#include "core/X87Numeric.h"
#include "building/BuildingStateIds.h"
static int32_t Add32(int32_t a,int32_t b) {return (int32_t)((uint32_t)a+(uint32_t)b);}
static HealthPlayerLive *Player(HealthRatingLive *c) {return &c->players[*c->currentPlayer];}
void CityHealthUpdateRatingLive(HealthRatingLive *c) {
    HealthPlayerLive *p=Player(c);
    p->plagueHouseCount=0;
    int shortcut=*c->robberWarning<2 && *c->scenarioPenalty==0;
    if(shortcut) {p->health=75;p->targetHealth=75;}
    else {
        int32_t total=0,weighted=0;
        for(int32_t id=1;id<4000;++id) {
            BuildingTypeRecord *b=&c->buildings[id];
            if(b->state!=BuildingStateInUse || !b->houseSize || !b->housePopulation) continue;
            total=Add32(total,b->housePopulation);
            HouseUpdateHealth(c->house,id,*c->recalculate);
            if(b->houseMalariaRisk==1000) {
                CityHealthSpreadPlague(c->disease,id);
                p=Player(c);p->plagueHouseCount=Add32(p->plagueHouseCount,1);
            } else if(b->housePlagueRisk==1000) HouseSpreadMalaria(c->disease,id);
            int32_t score=(b->houseMortuaryAccess?25:0)+(b->housePhysicianAccess?15:0)+(b->houseFoodVariety?10:0)+(b->houseFoodVariety>1?5:0)+(b->houseFoodVariety>2?5:0)+(b->houseFoodVariety&&b->housePhysicianAccess?40:0);
            /* 0056F7D4 holds binary32 0x3c23d70a; exact promotion to double. */
            const double factor=(double)0.01f;
            const double population=b->housePopulation;
            weighted=Add32(weighted,X87I32MultiplyPair(score,&factor,&population));
        }
        *c->recalculate=0;
        PercentageScaleResult percent=ScaleValueToPercent(weighted,total);
        if(percent.status!=PercentageScaleValue) {c->divideFault(c->user);return;}
        p=Player(c);p->targetHealth=percent.value;
        int32_t bonus=0;
        for(int i=0;i<10;++i) if(p->population<c->populationBonus[i][0]) {bonus=c->populationBonus[i][1];break;}
        p->targetHealth=Add32(percent.value,bonus);
        if(p->templeEnabled && BuildingGroupIndex(c->buildings,p->templeId)==4 && TempleUpgradePresent(c->buildings,Player(c)->templeId,1)) {
            int32_t value=AdjustByPercentage(Player(c)->targetHealth,105);
            Player(c)->targetHealth=value;
        }
        if((uint8_t)RandomGeneratorRollDisease(c->random,Player(c)->health)) CityStartPlague(c->gods,0);
        p=Player(c);
        int32_t old=p->health,message=0;
        if(old<p->targetHealth) {
            p->health=Add32(old,2);
            if(p->health>p->targetHealth) p->health=p->targetHealth;
            int32_t n=p->health;
            if(old/10!=n/10 && p->population>300 && n>=10 && n<40) message=98+n/10;
        } else if(old>p->targetHealth) {
            p->health=Add32(old,-2);
            if(p->health<p->targetHealth) p->health=p->targetHealth;
            int32_t n=p->health;
            if(((old/10!=n/10 && p->population>300)||n<20)&&n<40) message=95+(n<10?0:n/10);
        }
        if(message) {c->postMessage(c->user,message,0,0);p=Player(c);}
        if(p->health>100) p->health=100;
        if(p->health<0) p->health=0;
    }
    for(int32_t id=1;id<4000;++id) {
        BuildingTypeRecord *b=&c->buildings[id];
        if(b->state==BuildingStateInUse && b->houseSize && b->houseDiseaseState && b->houseDiseaseCountdown) {
            b->houseDiseaseCountdown=Add32(b->houseDiseaseCountdown,-1);
            if(!b->houseDiseaseCountdown) b->houseDiseaseState=0;
        }
    }
    if(!shortcut) {CityHealthDecreasePlagueDistance(c->disease);CityHealthPostDiseaseMessages(c->disease);}
}
