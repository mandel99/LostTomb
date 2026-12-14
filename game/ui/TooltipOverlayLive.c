#include "ui/TooltipOverlayLive.h"
#include "rendering/OverlayIds.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "ui/WindowIds.h"
#include "core/PercentageScale.h"
#include "runtime/StatusLogFormat.h"
#include "scenario/PlayerRecord.h"
#include <stddef.h>

const TooltipOverlayRule tooltipOverlayRules[52]={
    {1,1,0}, {1,1,0}, {0,0,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {0,1,0}, {0,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {0,0,0}, {0,0,1}, {2,1,0},
    {1,1,0}, {0,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0}, {1,1,0},
    {1,1,0}, {1,1,0}, {1,1,0}, {0,0,0}, {1,1,0}, {0,0,0},
    {1,1,0}, {0,1,0}, {1,1,0}, {0,0,0},
};
_Static_assert(sizeof(BuildingTypeRecord)==0x108,"native building stride");
_Static_assert(offsetof(BuildingTypeRecord,houseFood)==0x54,"food offset");
_Static_assert(offsetof(BuildingTypeRecord,housePopulation)==0x1c,"population offset");
_Static_assert(offsetof(BuildingTypeRecord,houseCrimeRisk)==0xe4,"risk offset");
_Static_assert(offsetof(HouseModel,foodTypes)==0x28,"model food offset");
/* The native inline strcpy measures the source first (repne scasb), then
   copies forward in dwords (rep movsd) and the remaining bytes (rep movsb),
   so an overlapping copy stops at the measured length. */
static void CopyCstr(char *d,const char *s){
    size_t n=0,i=0;while(s[n]!=0)++n;++n;
    for(;i+4<=n;i+=4){const char a=s[i],b=s[i+1],c=s[i+2],e=s[i+3];d[i]=a;d[i+1]=b;d[i+2]=c;d[i+3]=e;}
    for(;i<n;++i)d[i]=s[i];
}
static int32_t Level(uint8_t v,int32_t base){return base+(v==0?0:v>=80?1:v>=20?2:3);}
static int32_t Bands(int32_t v,int32_t base){return base+(v<=0?0:v<=200?1:v<=400?2:v<=600?3:v<=800?4:5);}
static int32_t Percent(int32_t n,int32_t d){return ScaleValueToPercent(n,d).value;}
static uint32_t CanImport(const TooltipOverlayLive *c,int32_t r){
    const ScenarioPlayerRuntime *p=(const ScenarioPlayerRuntime *)(const void *)c->players+*c->currentPlayer;
    return EmpireCanImportResourcePotentially(c->cities,c->limits,r,p->raTradeBonusMonths,p->raTradePenaltyMonths,p->raTradeMinorPenaltyMonths);
}
static void Activate(const TooltipOverlayLive *c){
    int32_t x=*c->anchorX,aux=*c->anchorAux,y=*c->anchorY;
    *c->panelX=x;*c->panelAux=aux;
    int32_t tile=*c->selectedTile,window=*c->window;
    *c->panelY=y;*c->panelReset=0;*c->panelTile=tile;*c->panelWindow=window;
    *c->textId=1;*c->panelKind=1;*c->redraw=1;
}
/* 004C9750 */
int32_t TooltipHandleOverlayLive(const TooltipOverlayLive *c){
    if(!*c->mode||*c->rightDown||*c->window!=WindowCity||*c->suppressFlood==1)return 0;
    int32_t tile=*c->selectedTile;if(!tile)return 0;
    int32_t overlay=*c->overlay;
    if(overlay==OverlayNone||overlay==OverlayRisksMenu||overlay==OverlayWaterMenu||overlay==OverlayEntertainmentMenu||overlay==OverlayEducationMenu||overlay==OverlayHealthMenu||overlay==OverlayAdministrationMenu)return 0;
    int32_t id=0,rawId=c->buildingGrid[tile];
    if(!(c->terrain[tile]&TerrainFlagRoad)&&c->buildings[rawId].buildingType!=FestivalSquare){
        id=BuildingFollowLink(c->buildings,rawId);overlay=*c->overlay;
    }
    const TooltipOverlayRule *rule=&c->rules[overlay];
    const BuildingTypeRecord *b=&c->buildings[id];
    if(rule->needsBuilding&&!id)return 0;
    if(rule->houseMode==1&&!b->houseSize)return 0;
    if(rule->houseMode==2&&b->houseSize)return 0;
    if(rule->needsFertility&&!c->fertility[tile])return 0;
    int32_t len=0,entry=-1,v;
    TextSelect(c->selection,0x42,0);overlay=*c->overlay;
    switch(overlay){
    case OverlayWater:
        if(id&&b->houseSize){v=b->houseWaterService;entry=v>=80?9:v>16?10:v>0?11:((c->terrain[tile]&TerrainFlagWellAccess)||b->hasWellAccess)?3:2;}
        else{uint32_t t=c->terrain[tile];if(t&0x2000u)entry=3;else if(t&0x80u)entry=1;else return 0;}break;
    case OverlayReligion:v=b->houseGodCount;entry=12+(v<0?0:v>6?6:v);break;
    case OverlayFire:entry=Bands(b->fireRisk,0x2e);break;
    case OverlayDamage:entry=Bands(b->damageRisk,0x34);break;
    case OverlayCrime:v=b->houseCrimeRisk;entry=v<=0?0x3a:v<=100?0x3b:v<=200?0x3c:v<=300?0x3d:v<500?0x3e:0x3f;break;
    case OverlayEntertainment:v=b->houseEntertainment;entry=0x40+(v<=0?0:v>=90?10:1+v/10);break;
    case OverlayJuggler:entry=Level(b->houseBoothAccess,0x4b);break;
    case OverlayMusician:entry=Level(b->houseBandstandAccess,0x4f);break;
    case OverlayDancer:entry=Level(b->housePavilionAccess,0x53);break;
    case OverlaySenetPlayers:entry=Level(b->houseSenetAccess,0x57);break;
    case OverlayZookeepers:entry=Level(b->houseZooAccess,0xa8);break;
    case OverlayEducation:if(b->houseEducationLevel<=2)entry=100+b->houseEducationLevel;break;
    case OverlayScribalSchools:entry=Level(b->houseSchoolAccess,0x13);break;
    case OverlayLibrary:entry=Level(b->houseLibraryAccess,0x17);break;
    case OverlayDentist:entry=Level(b->houseDentistAccess,0x1f);break;
    case OverlayApothecary:entry=Level(b->houseApothecaryAccess,0x23);break;
    case OverlayPhysician:v=b->housePhysicianAccess;entry=v==0?0x84:v<20?0x85:v<80?0x86:0x87;break;
    case OverlayMortuary:entry=Level(b->houseMortuaryAccess,0x27);break;
    case OverlayTaxIncome:
        v=BuildingHouseTaxIncome(c->buildings,id);
        if(v<=0)entry=b->taxCollectorService?0x2c:0x2b;
        else{len=StatusLogIntegerToText(c->integerText,v,0,0);CopyCstr(c->composed,c->integerText);entry=0x2d;}break;
    case OverlayDisease:c->disease(c->userData,id);break;
    case OverlayMalaria:c->malaria(c->userData,id);break;
    case OverlayGrain:c->goods(c->userData,id,Grain,0,&len);break;
    case OverlayChickpeas:c->goods(c->userData,id,Lettuce,2,&len);break;
    case OverlayPomegranates:c->goods(c->userData,id,Figs,5,&len);break;
    case OverlayFigs:c->goods(c->userData,id,Meat,1,&len);break;
    case OverlayMeat:c->goods(c->userData,id,Chickpeas,3,&len);break;
    case OverlayPottery:c->goods(c->userData,id,Pottery,9,&len);break;
    case OverlayJewelry:c->goods(c->userData,id,LuxuryGoods,11,&len);break;
    case OverlayLinen:c->goods(c->userData,id,Linen,10,&len);break;
    case OverlayBeer:c->goods(c->userData,id,Beer,8,&len);break;
    case OverlayBazaarAccess:{
        /* Native switch at 4CA37C maps resources 1..8 to sequential food slots. */
        int32_t pop=b->housePopulation;if(pop<=0)return 0;
        int32_t need=c->houseModels[b->subtype].foodTypes?pop:0,amount=0;
        for(int32_t r=1;r<=8;++r)if(EmpireCanProduceResource(c->supply,r)||CanImport(c,r))amount+=b->houseFood[r-1];
        if(!need)entry=0x68;
        else{v=Percent(amount,need);entry=v>1000?7:v>=500?6:v>0?5:4;}break;}
    case OverlayDesirability:v=c->desirability[tile];entry=v< -10?0xa2:v<0?0xa3:v<=15?0xa4:v<=40?0xa5:v<=70?0xa6:0xa7;break;
    case OverlayFertility:v=c->fertility[tile];entry=v==0?0x6d:v<25?0x6c:v<50?0x6b:v<75?0x6a:0x69;break;
    case OverlayLabor:v=Percent(b->housesCovered,300);entry=b->housesCovered<=0?0x5e:v<=20?0x5f:v<=40?0x60:v<=60?0x61:v<=80?0x62:0x63;break;
    case OverlayInfectedHousing:if(!b->houseSize)return 0;if(b->houseDiseaseState==1)entry=0x83;else if(b->houseDiseaseState==2)entry=0xac;else return 0;break;
    case OverlayEmptyHousing:if(!b->houseSize||b->housePopulation!=0)return 0;entry=0x9c;break;
    case OverlayProblems:if(!c->problems(c->userData,id))return 0;c->selection->current=0;Activate(c);return 1;
    case OverlayNative:case OverlayCityDefenses:case OverlayHideCliffs:return 0;
    case OverlayMagistrate:entry=Level(b->houseCourthouseAccess,0x9e);break;
    default:break;
    }
    if(entry>=0)TextSelect(c->selection,0x42,entry);
    if(c->selection->current)CopyCstr(c->composed+len,c->selection->current);
    Activate(c);return 1;
}
