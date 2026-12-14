#include "core/RecordGeometry.h"
#include "runtime/FrameGate.h"
#include "ui/ViewInvalidation.h"
#include "editor/ModalActions.h"
#include "editor/CityRouteButtons.h"
#include "editor/MonumentButtons.h"
#include "ui/VictoryDialog.h"
#include "runtime/CrtNumericBits.h"
#include "runtime/CrtUnwindState.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FrameProbe {
    bool frontLost;
    bool backLost;
    bool restoreOk;
    unsigned int frontChecks;
    unsigned int backChecks;
    unsigned int restoreCalls;
    unsigned int pauseCalls;
    unsigned int dispatchCalls;
} FrameProbe;

/* The DirectDraw DDERR_SURFACELOST result the gate compares against. */
#define ProbeSurfaceLostResult ((int32_t)0x887601C2u)

static FrameProbe *frameProbe;
static int probeFrontSurface;
static int probeBackSurface;

static int32_t ProbeSurfaceLost(void *surface)
{
    if (surface == &probeFrontSurface) {
        ++frameProbe->frontChecks;
        return frameProbe->frontLost ? ProbeSurfaceLostResult : 0;
    }
    ++frameProbe->backChecks;
    return frameProbe->backLost ? ProbeSurfaceLostResult : 0;
}

static int32_t ProbeRestore(void *context)
{
    FrameProbe *probe = context;
    ++probe->restoreCalls;
    return probe->restoreOk ? 1 : 0;
}

static void ProbePause(void *context)
{
    FrameProbe *probe = context;
    ++probe->pauseCalls;
}

static void ProbeDispatch(void *context)
{
    FrameProbe *probe = context;
    ++probe->dispatchCalls;
}

static FrameGateHooks ProbeHooks(FrameProbe *probe)
{
    FrameGateHooks hooks;
    frameProbe = probe;
    hooks.context = probe;
    hooks.surfaceIsLost = ProbeSurfaceLost;
    hooks.restoreSurfaces = ProbeRestore;
    hooks.pauseGame = ProbePause;
    hooks.dispatchFrame = ProbeDispatch;
    return hooks;
}

static void TestProjectionCopy(void)
{
    ProjectionRecord source = {
        1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u
    };
    ProjectionRecord destination = {0};

    ProjectionRecordCopy(&destination, &source);
    assert(destination.mapX == 1u);
    assert(destination.preservedWord3 == 4u);
    assert(destination.reverseSumStep == 9u);
    assert(destination.differenceScale == 13u);
}

static void TestProjectionUpdate(void)
{
    const ProjectionSettings settings = {4u, 2u};
    ProjectionRecord records[2] = {
        {.mapX = 10u, .mapY = 3u},
        {.mapX = 1u, .mapY = 2u}
    };

    ProjectionRecordsUpdate(records, 2, &settings);
    assert(records[0].mapTileOffset == 694u);
    assert(records[0].differenceStep == 21u);
    assert(records[0].sumStep == 39u);
    assert(records[0].reverseDifferenceStep == 0u - 21u);
    assert(records[0].reverseSumStep == 0u - 39u);
    assert(records[0].sumScale == 52u);
    assert(records[0].reverseDifferenceScale == 0u - 28u);
    assert(records[0].reverseSumScale == 0u - 52u);
    assert(records[0].differenceScale == 28u);
    assert(records[1].mapTileOffset == 457u);

    records[0].mapTileOffset = 123u;
    ProjectionRecordsUpdate(records, -1, &settings);
    assert(records[0].mapTileOffset == 123u);
}

static void TestFrameGate(void)
{
    unsigned int mask;

    /* Exhaust the six independent binary inputs of the reconstructed gate. */
    for (mask = 0u; mask < 64u; ++mask) {
        const bool haveFront = (mask & 1u) != 0u;
        const bool haveBack = (mask & 2u) != 0u;
        const bool frontLost = (mask & 4u) != 0u;
        const bool backLost = (mask & 8u) != 0u;
        const bool restoreOk = (mask & 16u) != 0u;
        const bool quit = (mask & 32u) != 0u;
        const bool observedFrontLoss = haveFront && frontLost;
        const bool checkBack = !observedFrontLoss && haveBack;
        const bool surfaceLost = observedFrontLoss || (checkBack && backLost);
        const bool restoreFailed = surfaceLost && !restoreOk;
        const bool expectedResult = !restoreFailed && !quit;
        void *const front = haveFront ? (void *)&probeFrontSurface : NULL;
        void *const back = haveBack ? (void *)&probeBackSurface : NULL;
        const uint8_t quitFlag = quit ? 1u : 0u;
        const FrameGateState state = {&front, &back, &quitFlag};
        FrameProbe probe = {0};
        FrameGateHooks hooks;

        probe.frontLost = frontLost;
        probe.backLost = backLost;
        probe.restoreOk = restoreOk;
        hooks = ProbeHooks(&probe);

        assert(FrameGateRun(&state, &hooks) == expectedResult);
        assert(probe.frontChecks == (haveFront ? 1u : 0u));
        assert(probe.backChecks == (checkBack ? 1u : 0u));
        assert(probe.restoreCalls == (surfaceLost ? 1u : 0u));
        assert(probe.pauseCalls == (restoreFailed ? 1u : 0u));
        assert(probe.dispatchCalls == (expectedResult ? 1u : 0u));
    }
}

static void TestViewInvalidation(void)
{
    ViewState state = {0, RedrawNone};
    ViewInvalidateIfEditing(&state);
    assert(state.redrawRequest == RedrawNone);

    state.redrawRequest = (uint8_t)7;
    ViewInvalidateIfEditing(&state);
    assert(state.redrawRequest == (uint8_t)7);

    state.layoutEditActive = 1;
    ViewInvalidateIfEditing(&state);
    assert(state.redrawRequest == RedrawAll);
}

typedef struct CohortPaletteProbe {
    EditorModalState *state;
    uint32_t events[2];
    uint32_t count;
    uint32_t mutate;
} CohortPaletteProbe;

static void CohortPaletteFirst(void *userData)
{
    CohortPaletteProbe *probe = userData;
    assert(probe->count < 2);
    probe->events[probe->count++] = 0x10000u +
        (uint32_t)probe->state->palette * 256u + probe->state->flagBca30c;
    if (probe->mutate) probe->state->palette = 0x7f;
}

static void CohortPaletteSecond(void *userData)
{
    CohortPaletteProbe *probe = userData;
    assert(probe->count < 2);
    probe->events[probe->count++] = 0x20000u +
        (uint32_t)probe->state->palette * 256u + probe->state->flagBca30c;
}

typedef struct CohortPermissionProbe {
    EditorCityRouteState *state;
    uint32_t result, cityAfter, getCity, getKind, setCity, setKind, value;
    uint32_t order, getDirty, setDirty;
} CohortPermissionProbe;

static int32_t CohortPermissionGet(void *userData, int32_t city, int32_t kind)
{
    CohortPermissionProbe *p = userData;
    p->getCity = (uint32_t)city;
    p->getKind = (uint32_t)kind;
    p->getDirty = p->state->redrawRequested;
    p->order = (p->order << 4) | 1u;
    p->state->selectedCity = (int32_t)p->cityAfter;
    p->state->buttonParameter = (p->state->buttonParameter + 1u) & 3u;
    return (int32_t)p->result;
}

static void CohortPermissionSet(void *userData, int32_t city,
    int32_t kind, int32_t value)
{
    CohortPermissionProbe *p = userData;
    p->setCity = (uint32_t)city;
    p->setKind = (uint32_t)kind;
    p->value = (uint32_t)value;
    p->setDirty = p->state->redrawRequested;
    p->order = (p->order << 4) | 2u;
}

static uint32_t CohortHash(uint32_t hash, uint32_t value)
{
    return (hash ^ value) * UINT32_C(16777619);
}

typedef struct CohortMonumentProbe {
    EditorMonumentState *state;
    uint32_t mutation, seed, pendingId, events, signature, items;
    int32_t count, x, y, slot;
} CohortMonumentProbe;

static void CohortMonumentMutate(CohortMonumentProbe *p, uint32_t flag)
{
    if (p->mutation & flag)
        p->state->buttonParameter = (p->state->buttonParameter + 1) % 3;
    if (p->mutation & 4u)
        for (int i = 0; i < 3; ++i)
            p->state->monumentDefinitionIds[i] =
                (int16_t)((p->state->monumentDefinitionIds[i] + 1) & 7);
}

static int32_t CohortMonumentGoods(void *userData, int32_t id)
{
    CohortMonumentProbe *p = userData;
    p->pendingId = (uint32_t)id;
    p->events = CohortHash(p->events, 1);
    p->events = CohortHash(p->events, (uint32_t)id);
    p->events = CohortHash(p->events, (uint32_t)p->state->buttonParameter);
    CohortMonumentMutate(p, 1);
    return (int32_t)(((uint32_t)id + p->seed) % 3u == 0 ?
        UINT32_C(0xab000100) : UINT32_C(0xdead0001));
}

static int32_t CohortMonumentAllowed(void *userData, int32_t era,
    const EditorMonumentDefinition *definition)
{
    CohortMonumentProbe *p = userData;
    const uint32_t values[] = {2, p->pendingId, (uint32_t)era,
        (uint32_t)definition->kind, (uint32_t)definition->subkind,
        (uint32_t)p->state->buttonParameter};
    for (int i = 0; i < 6; ++i) p->events = CohortHash(p->events, values[i]);
    CohortMonumentMutate(p, 2);
    return (int32_t)((p->pendingId + p->seed) % 4u == 1 ?
        UINT32_C(0x80000100) : UINT32_C(0xab000001));
}

static void CohortMonumentList(void *userData, int32_t x, int32_t y,
    int32_t count, int32_t group, void *target,
    enum EditorListTargetWidth width, int32_t prepared,
    int32_t inEditor, int32_t rows)
{
    CohortMonumentProbe *p = userData;
    p->x = x; p->y = y; p->count = count;
    p->slot = (int32_t)((int16_t *)target - p->state->monumentDefinitionIds);
    const uint32_t values[] = {(uint32_t)x, (uint32_t)y, (uint32_t)count,
        (uint32_t)group, (uint32_t)p->slot, (uint32_t)width,
        (uint32_t)prepared, (uint32_t)inEditor, (uint32_t)rows};
    p->signature = UINT32_C(2166136261);
    p->items = UINT32_C(2166136261);
    for (int i = 0; i < 9; ++i)
        p->signature = CohortHash(p->signature, values[i]);
    for (int i = 0; i < count; ++i)
        p->items = CohortHash(p->items, (uint32_t)p->state->selectItems[i]);
}

/* Batch ABI adapter for the existing offline test executable. Native oracle
 * supplies cases; this adapter contains no expected behavior or replacement
 * implementation. No host game is launched. */
static int Cohort100Probe(void)
{
    char line[256];
    while (fgets(line, sizeof(line), stdin)) {
        uint32_t p[8];
        char *cursor = line;
        for (int i = 0; i < 8; ++i) {
            char *end;
            p[i] = (uint32_t)strtoul(cursor, &end, 10);
            if (end == cursor) return 2;
            cursor = end;
        }
        if (p[0] <= 1) {
            EditorModalState state = {0};
            CohortPaletteProbe probe = {0};
            uint32_t result = 0;
            state.palette = (uint8_t)p[1];
            state.flagBca30c = (uint8_t)p[2];
            state.redrawRequested = (uint8_t)p[3];
            state.userData = &probe;
            state.refresh486e70 = CohortPaletteFirst;
            state.refresh4dea50 = CohortPaletteSecond;
            probe.state = &state;
            probe.mutate = p[4];
            if (p[0] == 0)
                result = EditorApplyPalette(&state, (uint8_t)p[1]);
            else
                EditorCyclePalette(&state);
            printf("[%u,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)p[0],
                (unsigned)state.palette, (unsigned)state.flagBca30c,
                (unsigned)state.redrawRequested, (unsigned)result,
                (unsigned)probe.count, (unsigned)probe.events[0],
                (unsigned)probe.events[1]);
        } else if (p[0] == 2) {
            EditorRoute routes[20] = {0};
            EditorCityRouteState state = {0};
            state.routes = routes;
            state.selectedRoute = (int32_t)p[1];
            state.empireTool = (int32_t)p[4];
            state.currentScreen = (uint8_t)p[5];
            state.redrawRequested = (uint8_t)p[6];
            if (p[1] >= 1 && p[1] < 20) {
                routes[p[1]].pointCount = (uint8_t)p[2];
                routes[p[1]].enabled = (uint8_t)p[3];
                routes[p[1]].sampleCount = (int32_t)p[7];
            }
            EditorRouteSelectionCompleted(&state);
            const EditorRoute *route = &routes[state.selectedRoute];
            printf("[%u,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)p[0],
                (unsigned)state.selectedRoute, (unsigned)state.empireTool,
                (unsigned)state.currentScreen, (unsigned)state.redrawRequested,
                (unsigned)route->pointCount, (unsigned)route->enabled,
                (unsigned)route->sampleCount);
        } else if (p[0] == 3) {
            EditorCityRouteState state = {0};
            state.buttonParameter = p[1];
            state.empireTool = (int32_t)p[2];
            for (uint32_t i = 0; i < 5; ++i)
                state.modeImages[i] = (int32_t)(p[3] + i * 256u);
            state.currentBuildingKind = (int32_t)p[4];
            state.selectedImage = (int32_t)p[5];
            state.routeEditActive = (int32_t)p[6];
            state.redrawRequested = (uint8_t)p[7];
            EditorRouteSelectModeImage(&state);
            printf("[3,%u,%u,%u,%u,%u,0,0]\n",
                (unsigned)state.currentBuildingKind,
                (unsigned)state.selectedImage, (unsigned)state.routeEditActive,
                (unsigned)state.redrawRequested, (unsigned)state.empireTool);
        } else if (p[0] == 4) {
            EditorCityRouteState state = {0};
            CohortPermissionProbe probe = {0};
            int32_t kinds[4];
            for (uint32_t i = 0; i < 4; ++i) kinds[i] = (int32_t)(p[6] + i);
            state.permissionKinds = kinds;
            state.buttonParameter = p[1];
            state.selectedCity = (int32_t)p[3];
            state.redrawRequested = (uint8_t)p[5];
            state.permissionGet = CohortPermissionGet;
            state.permissionSet = CohortPermissionSet;
            state.userData = &probe;
            probe.state = &state; probe.result = p[2]; probe.cityAfter = p[4];
            EditorRouteCyclePermission(&state);
            printf("[4,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)probe.getCity,
                (unsigned)probe.getKind, (unsigned)probe.setCity,
                (unsigned)probe.setKind, (unsigned)probe.value,
                (unsigned)state.redrawRequested,
                (unsigned)((probe.order << 16) | (probe.getDirty << 8) | probe.setDirty));
        } else if (p[0] == 5) {
            static const EditorMonumentDefinition definitions[8] = {
                {0,0}, {1,0}, {1,1}, {2,1}, {2,4}, {2,5}, {2,6}, {1,2}
            };
            EditorMonumentState state = {0};
            EditorMonumentOperations ops = {0};
            CohortMonumentProbe probe = {0};
            int32_t items[8] = {0};
            int16_t definitionIds[3] = {0};
            uint8_t animationSet = (uint8_t)p[3];
            state.buttonParameter = (int32_t)p[1];
            state.displayMode = (int32_t)p[2];
            state.animationSet = &animationSet;
            state.monumentDefinitionIds = definitionIds;
            state.definitionCount = 8; state.definitions = definitions;
            for (uint32_t i = 0; i < 3; ++i)
                state.monumentDefinitionIds[i] = (int16_t)((p[6] + i) & 7u);
            state.selectItems = items;
            probe.state = &state; probe.mutation = p[4]; probe.seed = p[5];
            probe.events = UINT32_C(2166136261);
            ops.userData = &probe; ops.goodsAvailable = CohortMonumentGoods;
            ops.definitionAllowed = CohortMonumentAllowed;
            ops.openList = CohortMonumentList;
            EditorSelectMonument(&state, &ops);
            printf("[5,%u,%u,%u,%u,%u,%u,%u]\n", (unsigned)probe.count,
                (unsigned)probe.x, (unsigned)probe.y, (unsigned)probe.slot,
                (unsigned)probe.signature, (unsigned)probe.items, (unsigned)probe.events);
        } else if (p[0] == 6) {
            const DefeatOptionState state = {
                (uint8_t)p[1], (uint8_t)p[2], (int32_t)p[3], (int32_t)p[4]
            };
            printf("[6,%u,0,0,0,0,0,0]\n", (unsigned)DefeatOptions(&state));
        } else if (p[0] == 7) {
            CrtNlgState state = {p[4], 0, 0, 0};
            const uint32_t result = CrtNotifyFrameFast(&state,p[1],p[2],p[3]);
            printf("[7,%u,%u,%u,%u,%u,0,0]\n", (unsigned)result,
                (unsigned)state.reserved00, (unsigned)state.destination,
                (unsigned)state.code, (unsigned)state.frame);
        } else if (p[0] == 8) {
            printf("[8,%u,0,0,0,0,0,0]\n",
                (unsigned)CrtDefaultX87ControlWord(p[1]));
        } else if (p[0] == 9) {
            printf("[9,%u,0,0,0,0,0,0]\n",
                (unsigned)CrtDoubleExponentClass(p[1]));
        } else if (p[0] == 10) {
            printf("[10,%u,0,0,0,0,0,0]\n",
                (unsigned)CrtX87StatusWord((int16_t)p[1]));
        } else if (p[0] == 11) {
            uint16_t updated = 0;
            const int32_t result = CrtUpdateX87ControlWord(
                (int16_t)p[1],p[2],p[3],&updated);
            printf("[11,%u,%u,0,0,0,0,0]\n", (unsigned)result, (unsigned)updated);
        } else return 3;
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--cohort100") == 0)
        return Cohort100Probe();
    TestProjectionCopy();
    TestProjectionUpdate();
    TestFrameGate();
    TestViewInvalidation();
    return 0;
}
