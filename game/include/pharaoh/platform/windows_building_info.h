#ifndef PHARAOH_PLATFORM_WINDOWS_BUILDING_INFO_H
#define PHARAOH_PLATFORM_WINDOWS_BUILDING_INFO_H

#include <stdint.h>

#include "pharaoh/ui/building_info_init_bindings.h"
#include "pharaoh/ui/building_info_monuments_live.h"

struct PharaohWindowsStartupHost;
struct PharaohMissionScene;
struct PharaohWindowsSimulation;
struct PharaohWindowsCityConstruction;

/* The world owners 0x004F7E50 reads when the building information window
   opens on a building or on a tile with walkers: the warning reset
   0x004E2AB0, the road access cells 0x00D3B4E4/E0, the worst-desirability
   search 0x0050F0F0, the house evolve text 0x00454190, the walker phrase
   0x0053C100, the advisor buttons 0x00515130 and the monument reports at
   0x00EADB38. Every pointer is the live owner of the running mission. */
typedef struct PharaohWindowsBuildingInfoWorld PharaohWindowsBuildingInfoWorld;

PharaohWindowsBuildingInfoWorld *pharaoh_windows_building_info_world_create(void);
void pharaoh_windows_building_info_world_destroy(PharaohWindowsBuildingInfoWorld *world);

/* Fills every provider of p except initializer and resources from the
   running mission. Returns 0 when an owner is not available yet. */
int32_t pharaoh_windows_building_info_world_bind(PharaohWindowsBuildingInfoWorld *world,
    struct PharaohWindowsStartupHost *host,struct PharaohMissionScene *scene,
    struct PharaohWindowsSimulation *simulation,
    struct PharaohWindowsCityConstruction *construction,
    PharaohBuildingInfoLiveContext *ui,PharaohBuildingInfoInitProviders *p);

/* The house window 0x0050E570 context: the pool 0x007999D8, the house
   models 0x0070CDCC, the road access map and the trade goods 0x0050E3C0
   reads (cultures 0x005D2A38, luxury industries 0x0078D728, the import
   status at 0x00EA40BC of the current player). NULL before the first bind. */
const PharaohInfoHouseContentContext *pharaoh_windows_building_info_world_house(
    PharaohWindowsBuildingInfoWorld *world,struct PharaohWindowsStartupHost *host,
    struct PharaohMissionScene *scene,const PharaohInfoWalkerContentContext *walkers);
/* The workshop, shrine and monument context of 0x004F94A0's 0x004F920C
   targets. Only the members the bound world owns are set; monument
   progress reports stay NULL, so those windows keep reporting missing context. */
const PharaohInfoMonumentsLiveContext *pharaoh_windows_building_info_world_monuments(
    PharaohWindowsBuildingInfoWorld *world,struct PharaohMissionScene *scene,
    const PharaohStorageInfoDrawContext *drawing,const PharaohInfoServicesLiveContext *services,
    const PharaohInfoIndustryLiveContext *industry);

#endif
