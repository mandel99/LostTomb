#include "ui/BuildingInfoPanels.h"

enum { GroupTerrain=41, GroupHints=13, GroupHouse=127, GroupVacant=128,
    TextNoPeople=0, TextRightClick=1, TextOccupants=20, TextTooMany=21,
    TextRoom=22, TextNoTax=23, TextTaxGenerated=24, TextTaxSoFar=25,
    TextNoCrime=26, TextThieves=32, TextHutsNeedFood=33,
    TextInfected=107, TextFrogs=109, TextVacant=1, TextNoRoad=2,
    GoodLaborAccess=40, EmployeesNeeded=1, NoPeopleCity=2,
    NoWorkersNearby=3, PoorAccess=4, LaborShiftAllocated=5, LaborShift=6 };

static void Emit(BuildingInfoContext *c,enum BuildingInfoCommandKind kind,
    int32_t group,int32_t text,int32_t value,int32_t x,int32_t y)
{ BuildingInfoCommand q={kind,group,text,value,x,y};c->emit(c->userData,&q); }
static const InfoWalker *GetWalker(const BuildingInfoContext *c,int32_t id)
{ return id>0&&(size_t)id<c->walkerCapacity?&c->walkers[id]:0; }

/* Partial typed dispatch reconstruction of Pharaoh.exe 0x004F94A0. */
void BuildingInfoDrawForeground(BuildingInfoContext *c)
{
    if(c->mode==c->modeTerrain)c->drawTerrainForeground(c->userData);
    else if(c->mode==c->modeLegion)c->drawLegionForeground(c->userData);
    else if(c->mode==c->modeBuilding)c->drawBuildingForeground(c->userData);
}
/* Partial typed input reconstruction of Pharaoh.exe 0x004F96E0. */
void BuildingInfoHandleInput(BuildingInfoContext *c)
{
    c->focusPrimary=0;
    if(c->rightReleased){c->handleRightClick(c->userData);return;}
    if(c->handleWindowButtons(c->userData)||c->mode==c->modeNone)return;
    if(c->mode==c->modeLegion){c->buttonRow(c->userData,c->modeLegion,&c->focusPrimary);c->buttonRow(c->userData,-c->modeLegion,&c->focusSecondary);return;}
    if(c->mode==c->modeTransport||c->mode==c->modeWarship){c->buttonRow(c->userData,c->mode,&c->focusPrimary);return;}
    if(c->walkerDrawn){c->handleWalkerList(c->userData);return;}
    if(c->mode==c->modeBuilding)c->handleBuildingButtons(c->userData);
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FA4A0. */
void BuildingInfoDrawNoInfo(BuildingInfoContext *c)
{ Emit(c,InfoPanel,0,0,0,0,0);Emit(c,InfoTitle,GroupTerrain,TextNoPeople,0,0,10);Emit(c,InfoHint,GroupHints,TextRightClick,0,0,c->heightBlocks*16-22); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FA780. */
void BuildingInfoDrawWalkerList(BuildingInfoContext *c)
{
    Emit(c,InfoInnerPanel,0,0,c->walkerCount,16,36);
    if(c->walkerCount<=0){Emit(c,InfoText,GroupTerrain,TextNoPeople,0,0,60);c->walkerDrawn=1;return;}
    for(int32_t i=0;i<c->walkerCount;++i)Emit(c,InfoWalkerPicture,0,i,c->walkerIds[i],i*70,i==c->selectedWalker);
    BuildingInfoDrawWalkerInfo(c,c->walkerIds[c->selectedWalker]);c->walkerDrawn=1;
}
/* Partial typed classification reconstruction of Pharaoh.exe 0x004FAB20. */
void BuildingInfoDrawWalkerInfo(BuildingInfoContext *c,int32_t id)
{ const InfoWalker *w=GetWalker(c,id);if(w){Emit(c,InfoInnerPanel,0,0,id,16,36);c->drawWalkerClass(c->userData,w);} }

static int32_t CrimeText(const BuildingInfoContext *c,int32_t sentiment)
{ for(size_t i=0;i<c->crimeThresholdCount;++i)if(sentiment>=c->crimeThresholds[i])return TextNoCrime+(int32_t)i;return TextThieves; }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC150. */
void HouseDrawPopulation(BuildingInfoContext *c,int32_t y)
{
    const InfoBuilding *b=c->building;Emit(c,InfoIcon,0,0,13,34,y+4);Emit(c,InfoNumber,0,0,b->population,50,y+14);Emit(c,InfoText,GroupHouse,TextOccupants,0,50,y+14);
    if(b->populationRoom<0){Emit(c,InfoNumber,0,0,-b->populationRoom,50,y+14);Emit(c,InfoText,GroupHouse,TextTooMany,0,50,y+14);}else if(b->populationRoom>0){Emit(c,InfoText,GroupHouse,TextRoom,0,50,y+14);Emit(c,InfoNumber,0,0,b->populationRoom,50,y+14);}
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC2D0. */
void HouseDrawTaxes(BuildingInfoContext *c,int32_t y)
{ const InfoBuilding *b=c->building;if(!b->taxCoverage){Emit(c,InfoText,GroupHouse,TextNoTax,0,36,y);return;}Emit(c,InfoText,GroupHouse,TextTaxGenerated,0,36,y);Emit(c,InfoAmount,0,0,b->taxIncome,36,y);Emit(c,InfoText,GroupHouse,TextTaxSoFar,0,36,y); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC3B0. */
void HouseDrawCrime(BuildingInfoContext *c,int32_t y)
{ Emit(c,InfoText,GroupHouse,CrimeText(c,c->building->sentiment),0,36,y); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x0050EFB0. */
void HouseDrawVacantLot(BuildingInfoContext *c)
{ Emit(c,InfoTitle,GroupVacant,0,0,0,8);Emit(c,InfoHint,GroupHints,TextRightClick,0,0,c->heightBlocks*16-22);BuildingInfoDrawWalkerList(c);Emit(c,InfoText,GroupVacant,c->closestRoad?TextVacant:TextNoRoad,0,0,c->heightBlocks*16-113); }

static int32_t EmploymentText(const BuildingInfoContext *c,int32_t laborers)
{
    const InfoBuilding *b=c->building;if(b->numWorkers>=laborers)return b->housesCovered<GoodLaborAccess?PoorAccess:EmployeesNeeded;
    if(c->cityPopulation<1)return NoPeopleCity;if(b->housesCovered<1)return NoWorkersNearby;if(b->housesCovered<GoodLaborAccess)return PoorAccess;
    return c->laborAllocated[b->laborCategory]>0?LaborShiftAllocated:LaborShift;
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC4F0. */
void BuildingDrawFarmWorkers(BuildingInfoContext *c,int32_t y,int32_t floodplain)
{ if(!floodplain){BuildingDrawEmployment(c,y,c->modelLaborers);return;}Emit(c,InfoText,0,c->building->numWorkers?6:5,0,65,y+10);Emit(c,InfoIcon,0,0,14,40,y+6); }
/* Partial semantic UI reconstruction of Pharaoh.exe 0x004FC5C0. */
void BuildingDrawEmployment(BuildingInfoContext *c,int32_t y,int32_t laborers)
{ int32_t text=EmploymentText(c,laborers);Emit(c,InfoIcon,0,0,14,40,y+6);Emit(c,InfoAmount,0,0,c->building->numWorkers,60,y+(text==EmployeesNeeded?16:10));Emit(c,InfoNumber,0,0,laborers,70,y+(text==EmployeesNeeded?16:10));if(text!=EmployeesNeeded)Emit(c,InfoText,0,text,0,70,y+26); }

/* Partial typed C reconstruction of Pharaoh.exe 0x0050E3C0. */
int32_t HouseTradeGoods(const HouseTradeContext *c,int32_t *counts,int32_t imports)
{
    if(!imports){if(c->canProduceGems)counts[0]=1;}else if(c->luxuryIndustryCount<1)counts[0]=1;
    for(size_t i=1;i<c->cityCount;++i){const TradeCity *city=&c->cities[i];if(city->inUse&&city->trading&&city->sellsLuxury&&city->hasLimit)++counts[city->luxurySlot];}
    if(imports)for(size_t i=1;i<c->cityCount;++i){const TradeCity *city=&c->cities[i];if(city->inUse&&c->importsLuxury&&city->sellsLuxury&&city->hasLimit)counts[city->luxurySlot]=0;}
    int32_t count=0;for(int32_t i=0;i<16;++i)if(counts[i])++count;return count;
}
/* Partial semantic UI reconstruction of Pharaoh.exe 0x0050E570. */
void HouseDraw(BuildingInfoContext *c)
{
    const InfoBuilding *b=c->building;if(b->population<1&&!b->sick){HouseDrawVacantLot(c);return;}
    Emit(c,InfoTitle,0,b->type,0,0,10);Emit(c,InfoInnerPanel,0,0,10,0,148);
    HouseDrawPopulation(c,154);HouseDrawTaxes(c,194);HouseDrawCrime(c,214);
    if(!b->foodTypes)Emit(c,InfoText,GroupHouse,TextHutsNeedFood,0,36,234);c->drawHouseInventory(c->userData,b);
    if(b->sick==c->sickDisease||b->sick==c->sickFrogs){Emit(c,InfoText,GroupHouse,b->sick==c->sickDisease?TextInfected:TextFrogs,0,36,76);Emit(c,InfoAmount,0,0,b->sickMonths,36,76);return;}
    c->drawHouseEvolve(c->userData,b);
}
