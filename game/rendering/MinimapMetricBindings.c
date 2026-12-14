#include "rendering/MinimapMetricBindings.h"
#include "core/PercentageScale.h"
#include "rendering/OverlayMetrics.h"

#include <string.h>

static int32_t Enabled(const MinimapMetricBindings *c,int mode,int slot)
{ return *c->serviceEnabled[mode][slot]; }

/* Overlay 4 calls 0x00434400 (the oracle total 0x00705C78 is never written). */
static int32_t Religion(void *data,int32_t id)
{
    MinimapMetricBindings *c=data;const BuildingTypeRecord *b=&c->native->buildings[id];
    const OverlayBuilding o={.type=b->buildingType,.houseSize=b->houseSize,
        .numGods=(uint8_t)b->houseGodCount};
    return OverlayReligionHeight(c->tileMetrics,&o);
}
static int32_t FireRisk(void *d,int32_t id){MinimapMetricBindings*c=d;return MinimapFireRiskHeight(c->native,id);}
static int32_t DamageRisk(void *d,int32_t id){MinimapMetricBindings*c=d;return MinimapDamageRiskHeight(c->native,id);}
/* Overlay 10 calls 0x00433E80 with the house crime risk +0xE4. */
static int32_t Crime(void *data,int32_t id)
{
    MinimapMetricBindings *c=data;const BuildingTypeRecord *b=&c->native->buildings[id];
    const OverlayBuilding o={.type=b->buildingType,.houseSize=b->houseSize,.crimeRisk=b->houseCrimeRisk};
    return OverlayCrimeHeight(&o);
}
/* Overlay 11 calls 0x00433ED0 over the venue kinds 30..37 and 226. */
static int32_t Entertainment(void *data,int32_t id)
{
    MinimapMetricBindings *c=data;const BuildingTypeRecord *b=&c->native->buildings[id];
    const OverlayBuilding o={.type=b->buildingType,.houseSize=b->houseSize,
        .entertainment=b->houseEntertainment};
    int32_t venues[9];
    for(int32_t k=0;k<8;++k) venues[k]=(int32_t)c->activeCounts[30+k];
    venues[8]=(int32_t)c->activeCounts[226];
    return OverlayEntertainmentHeight(&o,
        (int32_t)c->native->mapImage[*c->native->currentMapCell],
        c->native->activeSpriteImage,venues);
}
static int32_t Service12(void*d,int32_t id){MinimapMetricBindings*c=d;return BuildingServiceNeedBooth(c->native->buildings,id,Enabled(c,12,0),Enabled(c,12,1));}
static int32_t Service13(void*d,int32_t id){MinimapMetricBindings*c=d;return BuildingServiceNeedBandstand(c->native->buildings,id,Enabled(c,13,0),Enabled(c,13,1),Enabled(c,13,2));}
static int32_t Service14(void*d,int32_t id){MinimapMetricBindings*c=d;return BuildingServiceNeedPavilion(c->native->buildings,id,Enabled(c,14,0),Enabled(c,14,1),Enabled(c,14,2));}
static int32_t Service15(void*d,int32_t id){MinimapMetricBindings*c=d;return BuildingServiceNeedSenetHouse(c->native->buildings,id,Enabled(c,15,0),Enabled(c,15,1));}
static int32_t Service16(void*d,int32_t id){MinimapMetricBindings*c=d;return BuildingServiceNeedSenetHouse(c->native->buildings,id,Enabled(c,16,0),Enabled(c,16,1));}
static int32_t Service17(void*d,int32_t id){MinimapMetricBindings*c=d;return BuildingServiceNeedEducation(c->native->buildings,id,Enabled(c,17,0),Enabled(c,17,1));}
#define ONE(name,mode,fn) static int32_t name(void*d,int32_t id){MinimapMetricBindings*c=d;return fn(c->native->buildings,id,Enabled(c,mode,0));}
ONE(service18,18,BuildingServiceNeedSchool)
ONE(service19,19,BuildingServiceNeedLibrary)
ONE(service21,21,BuildingServiceNeedDentist)
ONE(service22,22,BuildingServiceNeedPhysician)
ONE(service23,23,BuildingServiceNeedApothecary)
ONE(service24,24,BuildingServiceNeedMortuary)
ONE(service45,45,BuildingServiceNeedWater)
ONE(service50,50,BuildingServiceNeedCourthouse)
static int32_t Tax(void*d,int32_t id){MinimapMetricBindings*c=d;return MinimapTaxIncomeHeight(c->native,id);}
static int32_t Food(void*data,int32_t id)
{MinimapMetricBindings*c=data;return OverlayFoodStockHeight(c->native->buildings,c->houseModels,id,*c->foodSupplyAvailable);}
static int32_t Fertility(void*d,int32_t tile){MinimapMetricBindings*c=d;return OverlayFertilityHeight(c->tileMetrics,tile);}
static int32_t Desirability(void*d,int32_t tile){MinimapMetricBindings*c=d;return OverlayDesirabilityHeight(c->tileMetrics,tile);}
/* Overlay 29 calls 0x00434A10. */
static int32_t Labor(void *data,int32_t id)
{
    MinimapMetricBindings *c=data;const BuildingTypeRecord *b=&c->native->buildings[id];
    const OverlayBuilding o={.houseSize=b->houseSize,.housesCovered=b->housesCovered};
    return OverlayLaborHeight(&o);
}
static int32_t One(void*d,int32_t id){(void)d;(void)id;return 1;}
static int32_t Missing(void*d,int32_t id){MinimapMetricBindings*c=d;return MinimapStorageDeliveryMissing(c->native,id);}
/* Overlay 43 calls 0x00433E00, which reads the house risk +0xFC, and
   overlay 48 calls 0x00433E40 with +0xE8, as their columns 0x2B/0x30 do.
   The record names of these two risks still follow the health update. */
static int32_t Malaria(void *data,int32_t id)
{
    MinimapMetricBindings *c=data;const BuildingTypeRecord *b=&c->native->buildings[id];
    const OverlayBuilding o={.houseSize=b->houseSize,.malariaRisk=b->housePlagueRisk};
    return OverlayMalariaHeight(&o);
}
static int32_t Disease(void *data,int32_t id)
{
    MinimapMetricBindings *c=data;const BuildingTypeRecord *b=&c->native->buildings[id];
    const OverlayBuilding o={.houseSize=b->houseSize,.plagueRisk=b->houseMalariaRisk};
    return OverlayDiseaseHeight(&o);
}
static int32_t Listed(void*data,int32_t id){MinimapMetricBindings*c=data;return BuildingTypeInList(c->native->buildings,id,c->overlayTypeList);}
static int32_t TerrainDamage(void*d,int32_t tile){MinimapMetricBindings*c=d;return OverlayDamageTerrainHeight(c->damageTerrain,tile);}
static int32_t LocalResource(void*d,int32_t id,int32_t kind,int32_t slot){MinimapMetricBindings*c=d;return MinimapResourceHeight(c->native,id,kind,slot);}

void MinimapBindNativeMetrics(MinimapBuilding *b,MinimapMetricBindings*c)
{
    b->metricUserData=c;b->height[4]=Religion;b->height[8]=FireRisk;b->height[9]=DamageRisk;
    b->height[10]=Crime;b->height[11]=Entertainment;b->height[12]=Service12;b->height[13]=Service13;
    b->height[14]=Service14;b->height[15]=Service15;b->height[16]=Service16;b->height[17]=Service17;
    b->height[18]=service18;b->height[19]=service19;b->height[21]=service21;b->height[22]=service22;
    b->height[23]=service23;b->height[24]=service24;b->height[25]=Tax;b->height[26]=Food;
    b->height[27]=Fertility;b->height[28]=Desirability;b->height[29]=Labor;b->height[30]=One;
    b->height[31]=Missing;b->height[43]=Malaria;b->height[45]=service45;b->height[48]=Disease;
    b->height[49]=Listed;b->height[50]=service50;b->terrainDamage=TerrainDamage;b->resourceHeight=LocalResource;
}
