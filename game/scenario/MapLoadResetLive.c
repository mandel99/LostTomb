#include "scenario/MapLoadResetLive.h"
#include "scenario/PlayerRecord.h"
#include "core/MemoryFill.h"
#include "map/GridGeometry.h"
#include "core/StaticObjects.h"
#include "runtime/PlatformMeasureSpeed.h"
/* 004D5980; final native JMP delegates to current-player block clear. */
void MapLoadResetLive(MapLoadResetContext *c){
    MemoryFillBytes(c->images,(uint32_t)(MapGridWidth*MapGridWidth*sizeof(uint32_t)),0);
    MapTerrainShrubToTree(&(MapTerrainRowsContext){c->terrain,c->rowCount,c->rowXStart,c->rowXEnd,c->rowStartOffset});
    FloodplainSettingsInitialize(c->floodSettings);
    if(*c->version<0x91){*c->pending=1;MapRevalidateWaterImages(c->surface);}
    for(unsigned i=0;i<0x32c4;++i)c->scratch[i]=UINT32_MAX;
    ActorWalkingNoOperation();c->updateMap(c->user);
    FloodsBuild(c->floodBuild,0,0,(int32_t)((uint32_t)*c->width-1u),(int32_t)((uint32_t)*c->height-1u));
    for(int32_t i=0;i<*c->eventCount;++i)(void)ScenarioEventReset(&c->events[i],c->eventRandom,*c->entryX,*c->entryY);
    for(int32_t i=0;i<150;++i)c->events[i].id=(int16_t)i;
    SceneLoadObeliskLibraries(c->assets);
    CityRecord *p=c->players+*c->player;
    p->festivalSquarePlaced=0;p->festivalSquareX=-1;p->festivalSquareY=-1;
    EmpireRefreshObjectImages(c->empire);EmpireRefreshCityImageDimensions(c->empire);
    for(unsigned i=0;i<200;++i)if(c->hitObjects[i].inUse&&c->hitObjects[i].kind==1)c->hitObjects[i].isOpen=0;
    for(unsigned i=1;i<=60;++i)c->cities[i].isOpen=0;
    *c->version=0xa0;CityViewCalculateMapBounds(c->view);
    *c->warshipWharfCount=BuildingCountActiveWarshipWharves(c->buildings,*c->highestId);
    NativePlayerKnownResourcesClear(c->players+*c->player);
}
