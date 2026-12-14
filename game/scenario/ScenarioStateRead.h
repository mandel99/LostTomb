#pragma once

#include "editor/RouteGeometry.h"
#include "runtime/ChunkIo.h"

#include <stdint.h>

typedef void (*ScenarioRouteFree)(void *userData, void *samples);
typedef void (*ScenarioRouteRebuild)(void *userData,
    EditorRoute *route);

void ScenarioRouteSamplesFree(EditorRoute *routes,
    uint32_t count, void *userData, ScenarioRouteFree release);
void ScenarioRoutesRebuild(EditorRoute *routes,
    uint32_t count, void *userData, ScenarioRouteRebuild rebuild);

typedef struct ScenarioStateReadContext {
    ChunkIoContext *chunkIo;
    ChunkDescriptor *descriptors; /* 0x005E17D8 */
    const void *header; /* 0x005E17C4 */
    const void *descriptorCount; /* 0x005E17CC */
    int32_t (*validateHeader)(void *userData, const void *header, /* 0x00562370 */
        const void *descriptorCount);
    EditorRoute *routes; /* 0x00776FB0 */
    uint32_t routeCount;
    int32_t *routeStateWord; /* 0x007770E4 */
    uint8_t *routeStateFlag; /* 0x007770F1 */
    void (*freeRouteSamples)(void *userData, void *samples); /* 0x00561A2B */
    void (*rebuildRoute)(void *userData, EditorRoute *route); /* 0x004D4720 */
    uint16_t *version75Words; /* 0x00784CE0 */
    uint32_t version75WordCount;
    uint32_t version75OneCount;
    uint16_t *version97Word; /* 0x00784B94 */
    void (*upgrade76)(void *userData); /* 0x004D17E0 */
    void (*upgrade7d)(void *userData); /* 0x004BD330 */
    void (*upgrade7f)(void *userData); /* 0x004D32D0 */
    void (*upgrade90)(void *userData); /* 0x004D3D80 */
    void (*upgrade98)(void *userData); /* 0x004D40C0 */
    void (*upgrade99)(void *userData); /* 0x004D19E0 */
    void (*upgrade9bFirst)(void *userData); /* 0x004D4080 */
    void (*upgrade9bSecond)(void *userData); /* 0x004D40A0 */
    void *version9bBytes; /* 0x00784D3A */
    uint32_t version9bByteCount;
    void (*upgrade9c)(void *userData); /* 0x004D1A70 */
    int32_t *lateValueD7b0; /* 0x0078D7B0 */
    int32_t *lateValueD7a8; /* 0x0078D7A8 */
    int32_t *lateValueD7a4; /* 0x0078D7A4 */
    uint8_t *lateFlags; /* 0x00784CBC */
    int32_t *lateValueD7ac; /* 0x0078D7AC */
    int32_t *lateValueD798; /* 0x0078D798 */
    int32_t *lateValueD7a0; /* 0x0078D7A0 */
    void *userData;
} ScenarioStateReadContext;

void ScenarioStateRead(ScenarioStateReadContext *context,
    int32_t file);
