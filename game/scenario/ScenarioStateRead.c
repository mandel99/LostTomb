#include "scenario/ScenarioStateRead.h"

#include <string.h>
#include "commerce/EmpireQueries.h"

enum {
    ScenarioChunkFirst = 1,
    ScenarioChunkEnd = 24
};

static void ReadDescriptorZero(ScenarioStateReadContext *context,
    int32_t file)
{
    ChunkDescriptor *descriptor = &context->descriptors[0];
    ChunkRead read = descriptor->codec == 0 ?
        context->chunkIo->readRaw : context->chunkIo->readCompressed;
    (void)read(context->chunkIo->userData, file,
        descriptor->destination,
        (uint32_t)descriptor->elementCount *
            (uint32_t)descriptor->elementSize);
}

void ScenarioRouteSamplesFree(EmpireRoute *routes,
    uint32_t count, void *userData, ScenarioRouteFree release)
{
    uint32_t index;

    for (index = 0; index < count; ++index) {
        EmpireRoute *route = &routes[index];
        if (route->path != NULL) {
            release(userData, route->path);
            route->path = NULL;
            route->pathCapacity = 0;
        }
    }
}

void ScenarioRoutesRebuild(EmpireRoute *routes,
    uint32_t count, void *userData, ScenarioRouteRebuild rebuild)
{
    uint32_t index;
    EmpireRoute *route;

    for (index = 0; index < count; ++index) {
        route = &routes[index];
        if (route->path == NULL && route->pathCapacity == 0 &&
            route->pointCount < 0x33 && route->kind < 3 &&
            route->step != 0 && route->step < 0x33) {
            rebuild(userData, route);
        } else {
            route->pathLength = 0;
            route->path = NULL;
            route->pointCount = 0;
            route->pathCapacity = 0;
            route->step = 5;
            route->inUse = 0;
            route->firstObject = -1;
            route->lastObject = -1;
            route->kind = 1;
        }
    }
}

/* Complete typed translation of Pharaoh.exe 0x004D4AE0. */
void ScenarioStateRead(ScenarioStateReadContext *context,
    int32_t file)
{
    int32_t index;
    int32_t version;

    ReadDescriptorZero(context, file);
    if (context->validateHeader(context->userData, context->header,
            context->descriptorCount) != 0) {
        context->chunkIo->setMessage(context->chunkIo->userData, 5, 0x18);
        context->chunkIo->setSecondaryMessage(
            context->chunkIo->userData, 5, 0x19);
        context->chunkIo->showError(context->chunkIo->userData,
            *context->chunkIo->messageTitle,
            *context->chunkIo->messageBody, 0);
        return;
    }

    context->chunkIo->fileVersion = 0xa0;
    context->chunkIo->storedSchemaPresent = 0;
    ScenarioRouteSamplesFree(context->routes,
        context->routeCount, context->userData, context->freeRouteSamples);

    for (index = ScenarioChunkFirst;
         index < ScenarioChunkEnd; ++index) {
        if (ChunkReadMigrate(context->chunkIo, index,
                context->descriptors, file) == 0)
            return;
    }

    context->routes[0].pointCount = 0;
    context->routes[0].pathLength = 0;
    ScenarioRoutesRebuild(context->routes,
        context->routeCount, context->userData, context->rebuildRoute);
    version = context->chunkIo->fileVersion;

    if (version < 0x75) {
        uint32_t word;
        for (word = 0; word < context->allowedBuildingCount; ++word)
            context->allowedBuildings[word] =
                (uint16_t)(word < context->allowedByDefaultCount);
    }
    if (version < 0x97) *context->predatorVariant = 0;
    if (version < 0x76) context->upgradeEmpireObjectStates(context->userData);
    if (version < 0x7d) context->resetFloodplainSettings(context->userData);
    if (version < 0x7f) context->upgradeWalkerFields(context->userData);
    if (version < 0x90) context->upgradeEventFields(context->userData);
    if (version < 0x98) context->upgradeEventResources(context->userData);
    if (version < 0x99) context->upgradeEmpireObjectFlags(context->userData);
    if (version < 0x9b) {
        context->upgradeZooAccess(context->userData);
        context->upgradeSquareShows(context->userData);
        memset(context->allowedBuildingsTail, 0, context->allowedBuildingsTailBytes);
    }
    if (version < 0x9c) context->upgradeWorkshopTables(context->userData);
    if (version < 0x9d) {
        *context->mapSweepCountdown = 0;
        *context->frogsCountdown = 0;
        *context->pyramidSpeedupCountdown = 0;
        context->animationSetBytes[0] = 1;
    }
    if (version < 0x9e) {
        *context->mapSweepTotal = 0;
        context->animationSetBytes[1] = 0;
        *context->mummiesMax = 10;
        *context->hailstormCountdown = 0;
    }
}
