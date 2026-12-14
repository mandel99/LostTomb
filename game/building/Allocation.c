#include "building/Allocation.h"
#include "building/FerryLinkIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include "scenario/SceneIndustry.h"
#include "simulation/IndustryQueries.h"
#include <stddef.h>
#include "ui/WarningIds.h"
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "commerce/WorkshopInputIds.h"
_Static_assert(sizeof(BuildingRecord)==264 && offsetof(BuildingRecord,granaryFreeSpace)==0x56 && offsetof(BuildingRecord,houseSentiment)==0xc2 && offsetof(BuildingRecord,houseCrimeRisk)==0xe4 && offsetof(BuildingRecord,houseMalariaRisk)==0xe8 && offsetof(BuildingRecord,waterDistance)==0xf4 && offsetof(BuildingRecord,marshDistance)==0xf8,"native allocation/health fields");
_Static_assert(offsetof(CityRecord,allocationReservedId)==0x5 && offsetof(CityRecord,healthRating)==0x18,"native player fields");
static int32_t UndoContains(BuildingAllocationContext *c,int32_t id)
{return NativeUndoContains(id,*c->undo.ready,*c->undo.mode,*c->undo.count,c->undo.ids);}
static bool Farm(void *data,int32_t id)
{BuildingAllocationContext *c=data;return (uint8_t)BuildingIsFarm(c->surface->buildings,id)!=0;}
static bool Occupied(void *data,int32_t id)
{
 BuildingAllocationContext *c=data;
 const BuildingRecord *b=&c->surface->buildings[id];
 /* Inline native894A0's coordinate adaptation; retain native AL consumption. */
 c->occupancy->gridOrigin=(uint32_t)c->surface->map->origin;
 const uint8_t result=(uint8_t)RegionHasActiveOccupant(c->occupancy,b->x,b->y,3,3);
 *c->surface->currentTile=c->occupancy->lastOrigin;
 return result!=0;
}
static int32_t FloodplainFarm(BuildingAllocationContext *c,int32_t id)
{const IndustryQueryContext q={.isFarm=Farm,.isOnFloodplain=Occupied,.userData=c};return BuildingIsFloodplainFarm(&q,id);}
/* Completed prior BuildingAllocator C, native0046A400; slots are not memset. */
int32_t BuildingAllocate(BuildingAllocationContext *c,uint32_t owner,uint32_t kind,int32_t x,int32_t y,int32_t contiguous,int32_t selected)
{
 uint32_t id=(uint32_t)selected,i,limit,start,serial,cell,value,Angle,quarter;
 int16_t type;
 if(!id){
  id=1;limit=(uint32_t)contiguous+1u;
  for(;;){
   if(!c->surface->buildings[id].state&&!UndoContains(c,(int32_t)id)){
    if(contiguous<=1)break;
    start=limit+(1u-(uint32_t)contiguous);
    if((int32_t)start>=(int32_t)limit)break;
    for(i=start;(int32_t)i<(int32_t)limit;++i)if(c->surface->buildings[i].state)goto next;
    for(i=start;(int32_t)i<(int32_t)limit;++i)if(UndoContains(c,(int32_t)i))goto next;
    break;
   }
next:
   ++id;++limit;if(id>=4000u)goto failure;
  }
 }else if(c->surface->buildings[id].state||UndoContains(c,(int32_t)id))goto failure;
 BuildingRecord *const b=&c->surface->buildings[id];
 b->state=BuildingStateCreated;b->player=(uint8_t)owner;b->reservedId=(c->players[owner].allocationReservedId);
 b->buildingType=(uint16_t)kind;b->size=(c->definitions[kind].size);
 serial=(*c->nextSerial);b->serialNumber=(uint16_t)serial;b->houseSentiment=50;b->distanceFromEntry=0;(*c->nextSerial)=serial+1u;
 b->houseSize=0;type=b->buildingType;
 if(type>=HouseCrudeHut&&type<=HouseSpaciousApartment)b->houseSize=1;
 else if(type>=HouseCommonResidence&&type<=HouseFancyResidence)b->houseSize=2;
 else if(type>=HouseCommonManor&&type<=HouseStatelyManor)b->houseSize=3;
 else if(type>=HouseModestEstate&&type<=HousePalatialEstate)b->houseSize=4;
 type=b->buildingType;b->subtype=(type>=HouseCrudeHut&&type<=HousePalatialEstate)?(uint16_t)(kind-HouseCrudeHut):WorkshopInputNone;
 b->secondaryResourceModel=WorkshopInputNone;
 if(b->houseSize){
  b->houseCrimeRisk=(c->houseModels[b->subtype].crimeBase);
  b->houseMalariaRisk=0;b->housePlagueRisk=0;HouseUpdateHealth(c->health,(int32_t)id,1);
 }else b->houseCrimeRisk=0;
 type=b->buildingType;
 if((type>=ShrineOsiris&&type<=ShrineGod9)||type==GatehouseUp)b->orientation=(uint8_t)(*c->rotation);
 else if(type>=SmallStatue&&type<=LargeStatue){
  value=(*c->rotation);Angle=(uint32_t)((int32_t)value%4);quarter=(uint32_t)((int32_t)(value+4u)/4);
  if((int32_t)quarter>=4)quarter=0;
  value=(uint32_t)((int32_t)(*c->surface->orientation)/2)+quarter+1u;if((int32_t)value>=4)value-=4u;
  b->orientation=(uint8_t)((uint8_t)(Angle<<4)+(uint8_t)value);
 }
 type=b->buildingType;
 /* This switch preserves every branch's ordered BYTE/WORD writes. */
 switch(type){
 case GrainFarm:b->resourceId=Grain;break;case LettuceFarm:b->resourceId=Lettuce;break;case PomegranatesFarm:b->resourceId=Pomegranates;break;
 case FlaxFarm:b->resourceId=Flax;break;case HennaFarm:b->resourceId=Henna;break;case ChickpeasFarm:b->resourceId=Chickpeas;break;case BarleyFarm:b->resourceId=Barley;break;
 case CattleRanch:b->resourceId=Meat;b->subtype=WorkshopInputStraw;break;case FigFarm:b->resourceId=Figs;break;case ReedGatherer:b->resourceId=Reeds;break;
 case StoneQuarry:b->resourceId=PlainStone;break;case SandstoneQuarry:b->resourceId=Sandstone;break;case LimestoneQuarry:b->resourceId=Limestone;break;case GraniteQuarry:b->resourceId=Granite;break;
 case GoldMine:b->resourceId=Gold;break;case CopperMine:b->resourceId=Copper;break;case GemstoneMine:b->resourceId=Gems;break;case WoodCutter:b->resourceId=Wood;break;
 case ClayPit:b->resourceId=Clay;break;case Brewery:b->resourceId=Beer;b->subtype=WorkshopInputBarley;break;case Weaver:b->resourceId=Linen;b->subtype=WorkshopInputFlax;break;
 case PapyrusMaker:b->resourceId=Papyrus;b->subtype=WorkshopInputReeds;break;case Brickworks:b->resourceId=Bricks;b->subtype=WorkshopInputClay;b->secondaryResourceModel=WorkshopInputStraw;break;
 case LampMaker:b->resourceId=Lamps;b->subtype=WorkshopInputOil;b->secondaryResourceModel=WorkshopInputPottery;break;case PaintMaker:b->resourceId=Paint;b->subtype=WorkshopInputHenna;break;
 case ChariotMaker:b->resourceId=Chariots;b->subtype=WorkshopInputWood;break;case Weaponsmith:b->resourceId=Weapons;b->subtype=WorkshopInputCopper;break;
 case Jeweler:b->resourceId=LuxuryGoods;b->subtype=WorkshopInputGems;break;case Potter:b->resourceId=Pottery;b->subtype=WorkshopInputClay;break;
 case CarpentersGuild:b->resourceId=ResourceNone;b->subtype=WorkshopInputWood;break;case ArtisansGuild:b->resourceId=ResourceNone;b->subtype=WorkshopInputPaint;b->secondaryResourceModel=WorkshopInputClay;break;
 case BricklayersGuild:case StonemasonsGuild:b->resourceId=ResourceNone;b->subtype=WorkshopInputNone;break;case Recruiter:b->resourceId=ResourceNone;b->subtype=WorkshopInputWeapons;b->secondaryResourceModel=WorkshopInputChariots;break;
 case Shipwright:b->resourceId=ResourceNone;b->subtype=WorkshopInputWood;BuildingRepairQueueAdd(c->surface->buildings,(int32_t)id,c->repairQueue,c->outputDebug,c->debugUserData);break;
 case VillagePalaceUp:case TownPalaceUp:case CityPalace:b->resourceId=ResourceNone;b->subtype=WorkshopInputGold;break;case Library:case ScribalSchool:b->resourceId=ResourceNone;b->subtype=WorkshopInputPapyrus;break;
 case Mortuary:b->resourceId=ResourceNone;b->subtype=WorkshopInputLinen;break;case SenetHouse:b->resourceId=ResourceNone;b->subtype=WorkshopInputBeer;break;
 default:b->resourceId=ResourceNone;if(type==Zoo){b->subtype=WorkshopInputGameMeat;b->secondaryResourceModel=WorkshopInputStraw;}break;
 }
 type=b->buildingType;if(type==Granary||type==GranaryUp)b->granaryFreeSpace=3200;
 cell=(c->surface->map->origin)+(uint32_t)y*228u+(uint32_t)x;b->x=(uint16_t)x;b->y=(uint16_t)y;b->gridOffset=cell;
 value=(c->surface->random[cell])&127u;b->spawnWaitRandom=(uint8_t)value;b->walkerRoamDirection=(uint8_t)(value&6u);b->isFireProof=(c->definitions[kind].native04);
 b->hasWaterNearby=(uint8_t)MapPatternHasWater(c->surface->map->terrain,c->surface->map->origin,x,y,c->waterPatterns,b->size);
 if(b->buildingType==FerryLanding){
  value=(*c->ferryState);if(value==FerryLinkNone)(*c->firstFerry)=id;
  else if(value==FerryLinkFirstPlaced||value==FerryLinkExistingFirst){value=(*c->firstFerry);b->linkedFerryBuildingId=value;c->surface->buildings[value].linkedFerryBuildingId=id;}
 }
 type=b->buildingType;if(type==Booth||type==Bandstand||type==Pavilion){
  b->bazaarPotterySupply=0;b->bazaarJewelrySupply=0;b->bazaarLinenSupply=0;b->bazaarBeerSupply=0;b->jugglerShowDays=0;b->musicianShowDays=0;b->templeUpgrade=0;
 }
 type=b->buildingType;
 if(type==HuntingLodge||type==WoodCutter||type==CarpentersGuild||type==BricklayersGuild||type==StonemasonsGuild||type==ArtisansGuild||type==ReedGatherer||FloodplainFarm(c,(int32_t)id)||b->buildingType==WorkCamp)b->assignedWalkerCount=0;
 if((int32_t)(*c->highestId)<=(int32_t)id)(*c->highestId)=id;
 return (int32_t)id;
failure:CityWarningPost(c->warnings,WarningDataLimitReachedSeeReadme);return 0;
}
