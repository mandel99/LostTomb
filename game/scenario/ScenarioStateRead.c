#include "scenario/ScenarioStateRead.h"

#include <string.h>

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

void ScenarioRouteSamplesFree(EditorRoute *routes,
    uint32_t count, void *userData, ScenarioRouteFree release)
{
    uint32_t index;

    for (index = 0; index < count; ++index) {
        EditorRoute *route = &routes[index];
        if (route->samples != NULL) {
            release(userData, route->samples);
            route->samples = NULL;
            route->capacity = 0;
        }
    }
}

void ScenarioRoutesRebuild(EditorRoute *routes,
    uint32_t count, void *userData, ScenarioRouteRebuild rebuild)
{
    uint32_t index;
    EditorRoute *route;

    for (index = 0; index < count; ++index) {
        route = &routes[index];
        if (route->samples == NULL && route->capacity == 0 &&
            route->pointCount < 0x33 && route->kind < 3 &&
            route->spacing != 0 && route->spacing < 0x33) {
            rebuild(userData, route);
        } else {
            route->sampleCount = 0;
            route->samples = NULL;
            route->pointCount = 0;
            route->capacity = 0;
            route->spacing = 5;
            route->enabled = 0;
            route->firstCity = -1;
            route->lastCity = -1;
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

    *context->routeStateFlag = 0;
    *context->routeStateWord = 0;
    ScenarioRoutesRebuild(context->routes,
        context->routeCount, context->userData, context->rebuildRoute);
    version = context->chunkIo->fileVersion;

    if (version < 0x75) {
        uint32_t word;
        for (word = 0; word < context->version75WordCount; ++word)
            context->version75Words[word] =
                (uint16_t)(word < context->version75OneCount);
    }
    if (version < 0x97) *context->version97Word = 0;
    if (version < 0x76) context->upgrade76(context->userData);
    if (version < 0x7d) context->upgrade7d(context->userData);
    if (version < 0x7f) context->upgrade7f(context->userData);
    if (version < 0x90) context->upgrade90(context->userData);
    if (version < 0x98) context->upgrade98(context->userData);
    if (version < 0x99) context->upgrade99(context->userData);
    if (version < 0x9b) {
        context->upgrade9bFirst(context->userData);
        context->upgrade9bSecond(context->userData);
        memset(context->version9bBytes, 0, context->version9bByteCount);
    }
    if (version < 0x9c) context->upgrade9c(context->userData);
    if (version < 0x9d) {
        *context->lateValueD7b0 = 0;
        *context->lateValueD7a8 = 0;
        *context->lateValueD7a4 = 0;
        context->lateFlags[0] = 1;
    }
    if (version < 0x9e) {
        *context->lateValueD7ac = 0;
        context->lateFlags[1] = 0;
        *context->lateValueD798 = 10;
        *context->lateValueD7a0 = 0;
    }
}
