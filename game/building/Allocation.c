#include "building/Allocation.h"
#include "building/FerryLinkIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include "scenario/SceneIndustry.h"
#include "simulation/IndustryQueries.h"
#include <stddef.h>
#include "ui/WarningIds.h"
_Static_assert(sizeof(BuildingTypeRecord)==264 && offsetof(BuildingTypeRecord,allocationNative56)==0x56 && offsetof(BuildingTypeRecord,houseSentiment)==0xc2 && offsetof(BuildingTypeRecord,nativeE4)==0xe4 && offsetof(BuildingTypeRecord,houseMalariaRisk)==0xe8 && offsetof(BuildingTypeRecord,healthDistance4)==0xf4 && offsetof(BuildingTypeRecord,healthDistance40000)==0xf8,"native allocation/health fields");
_Static_assert(offsetof(ScenarioPlayerRuntime,allocationReservedId)==0x5 && offsetof(ScenarioPlayerRuntime,healthRating)==0x18,"native player fields");
static int32_t UndoContains(BuildingAllocationContext *c,int32_t id)
{return NativeUndoContains004851b0(id,*c->undo.ready,*c->undo.mode,*c->undo.count,c->undo.ids);}
static bool Farm(void *data,int32_t id)
{BuildingAllocationContext *c=data;return (uint8_t)BuildingIsFarm(c->surface->buildings,id)!=0;}
static bool Occupied(void *data,int32_t id)
{
 BuildingAllocationContext *c=data;
 const BuildingTypeRecord *b=&c->surface->buildings[id];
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
 BuildingTypeRecord *const b=&c->surface->buildings[id];
 b->state=3;b->player=(uint8_t)owner;b->reservedId=(c->players[owner].allocationReservedId);
 b->buildingType=(uint16_t)kind;b->size=(c->definitions[kind].size);
 serial=(*c->nextSerial);b->runtimeValue016=(uint16_t)serial;b->houseSentiment=50;b->distanceFromEntry=0;(*c->nextSerial)=serial+1u;
 b->houseSize=0;type=b->buildingType;
 if(type>=10&&type<=19)b->houseSize=1;
 else if(type>=20&&type<=23)b->houseSize=2;
 else if(type>=24&&type<=27)b->houseSize=3;
 else if(type>=28&&type<=29)b->houseSize=4;
 type=b->buildingType;b->subtype=(type>=10&&type<=29)?(uint16_t)(kind-10u):0;
 b->secondaryResourceModel=0;
 if(b->houseSize){
  b->nativeE4=(c->houseModels[b->subtype].crimeBase);
  b->houseMalariaRisk=0;b->housePlagueRisk=0;HouseUpdateHealth(c->health,(int32_t)id,1);
 }else b->nativeE4=0;
 type=b->buildingType;
 if((type>=ShrineOsiris&&type<=ShrineGod9)||type==GatehouseUp)b->reservedAa[0]=(uint8_t)(*c->rotation);
 else if(type>=41&&type<=43){
  value=(*c->rotation);Angle=(uint32_t)((int32_t)value%4);quarter=(uint32_t)((int32_t)(value+4u)/4);
  if((int32_t)quarter>=4)quarter=0;
  value=(uint32_t)((int32_t)(*c->surface->orientation)/2)+quarter+1u;if((int32_t)value>=4)value-=4u;
  b->reservedAa[0]=(uint8_t)((uint8_t)(Angle<<4)+(uint8_t)value);
 }
 type=b->buildingType;
 /* This switch preserves every branch's ordered BYTE/WORD writes. */
 switch(type){
 case GrainFarm:b->resourceId=1;break;case LettuceFarm:b->resourceId=3;break;case PomegranatesFarm:b->resourceId=5;break;
 case FlaxFarm:b->resourceId=16;break;case HennaFarm:b->resourceId=32;break;case ChickpeasFarm:b->resourceId=4;break;case BarleyFarm:b->resourceId=14;break;
 case CattleRanch:b->resourceId=2;b->subtype=13;break;case FigFarm:b->resourceId=6;break;case ReedGatherer:b->resourceId=22;break;
 case StoneQuarry:b->resourceId=24;break;case SandstoneQuarry:b->resourceId=30;break;case LimestoneQuarry:b->resourceId=25;break;case GraniteQuarry:b->resourceId=26;break;
 case GoldMine:b->resourceId=21;break;case CopperMine:b->resourceId=29;break;case GemstoneMine:b->resourceId=18;break;case WoodCutter:b->resourceId=20;break;
 case ClayPit:b->resourceId=11;break;case Brewery:b->resourceId=15;b->subtype=9;break;case Weaver:b->resourceId=17;b->subtype=1;break;
 case PapyrusMaker:b->resourceId=23;b->subtype=11;break;case Brickworks:b->resourceId=12;b->subtype=5;b->secondaryResourceModel=13;break;
 case LampMaker:b->resourceId=34;b->subtype=23;b->secondaryResourceModel=24;break;case PaintMaker:b->resourceId=33;b->subtype=20;break;
 case ChariotMaker:b->resourceId=28;b->subtype=4;break;case Weaponsmith:b->resourceId=10;b->subtype=17;break;
 case Jeweler:b->resourceId=19;b->subtype=10;break;case Potter:b->resourceId=13;b->subtype=5;break;
 case CarpentersGuild:b->resourceId=0;b->subtype=4;break;case ArtisansGuild:b->resourceId=0;b->subtype=25;b->secondaryResourceModel=5;break;
 case BricklayersGuild:case StonemasonsGuild:b->resourceId=0;b->subtype=0;break;case Recruiter:b->resourceId=0;b->subtype=8;b->secondaryResourceModel=14;break;
 case Shipwright:b->resourceId=0;b->subtype=4;BuildingRepairQueueAdd(c->surface->buildings,(int32_t)id,c->repairQueue,c->outputDebug,c->debugUserData);break;
 case VillagePalaceUp:case TownPalaceUp:case CityPalace:b->resourceId=0;b->subtype=15;break;case Library:case ScribalSchool:b->resourceId=0;b->subtype=12;break;
 case Mortuary:b->resourceId=0;b->subtype=16;break;case SenetHouse:b->resourceId=0;b->subtype=19;break;
 default:b->resourceId=0;if(type==Zoo){b->subtype=22;b->secondaryResourceModel=13;}break;
 }
 type=b->buildingType;if(type==Granary||type==GranaryUp)b->allocationNative56=3200;
 cell=(c->surface->map->origin)+(uint32_t)y*228u+(uint32_t)x;b->x=(uint16_t)x;b->y=(uint16_t)y;b->gridOffset=cell;
 value=(c->surface->random[cell])&127u;b->reserved45[8]=(uint8_t)value;b->reserved33[1]=(uint8_t)(value&6u);b->reserved45[7]=(c->definitions[kind].native04);
 b->renderNativeC0=(uint8_t)MapPatternHasWater(c->surface->map->terrain,c->surface->map->origin,x,y,c->waterPatterns,b->size);
 if(b->buildingType==FerryLanding){
  value=(*c->ferryState);if(value==FerryLinkNone)(*c->firstFerry)=id;
  else if(value==FerryLinkFirstPlaced||value==FerryLinkExistingFirst){value=(*c->firstFerry);b->linkedFerryBuildingId=value;c->surface->buildings[value].linkedFerryBuildingId=id;}
 }
 type=b->buildingType;if(type==Booth||type==Bandstand||type==Pavilion){
  b->bazaarPotterySupply=0;b->bazaarJewelrySupply=0;b->bazaarLinenSupply=0;b->bazaarBeerSupply=0;b->runtimeValueA7=0;b->runtimeValueA8=0;b->templeUpgrade=0;
 }
 type=b->buildingType;
 if(type==HuntingLodge||type==WoodCutter||type==CarpentersGuild||type==BricklayersGuild||type==StonemasonsGuild||type==ArtisansGuild||type==ReedGatherer||FloodplainFarm(c,(int32_t)id)||b->buildingType==WorkCamp)b->runtimeValueA6=0;
 if((int32_t)(*c->highestId)<=(int32_t)id)(*c->highestId)=id;
 return (int32_t)id;
failure:CityWarningPost(c->warnings,WarningDataLimitReachedSeeReadme);return 0;
}
