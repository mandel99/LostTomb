#include "scenario/MapLoadResetLive.h"
#include "scenario/PlayerRecord.h"
#include "core/MemoryFill.h"
#include "core/StaticObjects.h"
#include "runtime/PlatformMeasureSpeed.h"
_Static_assert(sizeof(EmpireHitObject)==98,"hit object stride");
_Static_assert(sizeof(RouteResetRecord)==106,"route stride");
/* 004D5980; final native JMP delegates to current-player block clear. */
void MapLoadResetLive(MapLoadResetContext *c){
    MemoryFillBytes(c->images,0x32c40,0);
    MapTerrainShrubToTree(&(MapTerrainRowsContext){c->terrain,c->rowCount,c->rowXStart,c->rowXEnd,c->rowStartOffset});
    FloodplainSettingsInitialize(c->floodSettings);
    if(*c->version<0x91){*c->pending=1;MapRevalidateWaterImages(c->surface);}
    for(unsigned i=0;i<0x32c4;++i)c->scratch[i]=UINT32_MAX;
    ActorWalkingNoOperation();c->updateMap(c->user);
    FloodsBuild(c->floodBuild,0,0,(int32_t)((uint32_t)*c->width-1u),(int32_t)((uint32_t)*c->height-1u));
    for(int32_t i=0;i<*c->eventCount;++i)(void)ScenarioEventReset(&c->events[i],c->eventRandom,*c->entryX,*c->entryY);
    for(int32_t i=0;i<150;++i)c->events[i].id=(int16_t)i;
    SceneLoadObeliskLibraries(c->assets);
    ScenarioPlayerRuntime *p=(ScenarioPlayerRuntime*)(void*)c->players+*c->player;
    p->festivalSquarePlaced=0;p->festivalSquareX=-1;p->festivalSquareY=-1;
    EmpireRefreshObjectImages(c->empire);EmpireRefreshCityImageDimensions(c->empire);
    for(unsigned i=0;i<200;++i)if(c->hitObjects[i].inUse&&c->hitObjects[i].type==1)c->hitObjects[i].reserved18[3]=0;
    for(unsigned i=0;i<60;++i)c->routeViews[i].bytes[0]=0;
    *c->version=0xa0;CityViewCalculateMapBounds(c->view);
    *c->typeB6Count=BuildingCountActiveTypeB6(c->buildings,*c->highestId);
    NativeCurrentPlayerBlockClear004d4040((ScenarioPlayerRuntime*)(void*)c->players+*c->player);
}
