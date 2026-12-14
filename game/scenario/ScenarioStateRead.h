#pragma once

#include "editor/RouteGeometry.h"
#include "runtime/ChunkIo.h"

#include <stdint.h>
#include "commerce/EmpireQueries.h"

typedef void (*ScenarioRouteFree)(void *userData, void *samples);
typedef void (*ScenarioRouteRebuild)(void *userData,
    EmpireRoute *route);

void ScenarioRouteSamplesFree(EmpireRoute *routes,
    uint32_t count, void *userData, ScenarioRouteFree release);
void ScenarioRoutesRebuild(EmpireRoute *routes,
    uint32_t count, void *userData, ScenarioRouteRebuild rebuild);

typedef struct ScenarioStateReadContext {
    ChunkIoContext *chunkIo;
    ChunkDescriptor *descriptors; /* 0x005E17D8 */
    const void *header; /* 0x005E17C4 */
    const void *descriptorCount; /* 0x005E17CC */
    int32_t (*validateHeader)(void *userData, const void *header, /* 0x00562370 */
        const void *descriptorCount);
    EmpireRoute *routes; /* 0x00776FB0 */
    uint32_t routeCount;
    void (*freeRouteSamples)(void *userData, void *samples); /* 0x00561A2B */
    void (*rebuildRoute)(void *userData, EmpireRoute *route); /* 0x004D4720 */
    uint16_t *allowedBuildings; /* 0x00784CE0 */
    uint32_t allowedBuildingCount;
    uint32_t allowedByDefaultCount;
    uint16_t *predatorVariant; /* 0x00784B94 */
    void (*upgradeEmpireObjectStates)(void *userData); /* 0x004D17E0 */
    void (*resetFloodplainSettings)(void *userData); /* 0x004BD330 */
    void (*upgradeWalkerFields)(void *userData); /* 0x004D32D0 */
    void (*upgradeEventFields)(void *userData); /* 0x004D3D80 */
    void (*upgradeEventResources)(void *userData); /* 0x004D40C0 */
    void (*upgradeEmpireObjectFlags)(void *userData); /* 0x004D19E0 */
    void (*upgradeZooAccess)(void *userData); /* 0x004D4080 */
    void (*upgradeSquareShows)(void *userData); /* 0x004D40A0 */
    void *allowedBuildingsTail; /* 0x00784D3A */
    uint32_t allowedBuildingsTailBytes;
    void (*upgradeWorkshopTables)(void *userData); /* 0x004D1A70 */
    int32_t *mapSweepCountdown; /* 0x0078D7B0 */
    int32_t *frogsCountdown; /* 0x0078D7A8 */
    int32_t *pyramidSpeedupCountdown; /* 0x0078D7A4 */
    uint8_t *animationSetBytes; /* 0x00784CBC */
    int32_t *mapSweepTotal; /* 0x0078D7AC */
    int32_t *mummiesMax; /* 0x0078D798 */
    int32_t *hailstormCountdown; /* 0x0078D7A0 */
    void *userData;
} ScenarioStateReadContext;

void ScenarioStateRead(ScenarioStateReadContext *context,
    int32_t file);
