#pragma once

#include "map/BuildingAccessQueries.h"
#include "map/AccessRouting.h"
#include "map/SurfaceTiles.h"
#include "scenario/SceneRouting.h"
#include "runtime/CityView.h"

typedef uint8_t (*BuildingAccessPositionFunction)(void *userData,
    int32_t building, int32_t *x, int32_t *y);

/* The monument access-position finders write the result cells 0x00D3B4E4
   and 0x00D3B4E0. The sun temple and mausoleum finders are cdecl; the others
   are methods of the monument objects named after their addresses. */
typedef struct BuildingAccessOperations {
    void *userData;
    BuildingAccessPositionFunction sunTemplePosition; /* 0x00542F40 */
    BuildingAccessPositionFunction libraryPosition;    /* 0x0040EB90, 0x006FD5D8 */
    BuildingAccessPositionFunction entrancePosition;   /* 0x00401AF0, 0x006DE650 */
    BuildingAccessPositionFunction caesareumPosition;  /* 0x00417490, 0x006FD368 */
    BuildingAccessPositionFunction lighthousePosition; /* 0x004E6AE0, 0x006DE548 */
    BuildingAccessPositionFunction mausoleumPosition;  /* 0x004E0C50 */
    BuildingAccessPositionFunction smallTombPosition; /* 0x00545A30, 0x006F9320 */
    BuildingAccessPositionFunction mediumTombPosition; /* 0x00558F00, 0x006F5648 */
    BuildingAccessPositionFunction largeTombPosition; /* 0x00556230, 0x006DE9E0 */
    BuildingAccessPositionFunction grandTombPosition; /* 0x0054F8A0, 0x006E9188 */
    void (*displaceHouse)(void *, int32_t player, int32_t x, int32_t y,
        int32_t population); /* 00459020 */
    void (*postProblem)(void *, int32_t message, int32_t a, int32_t b); /* 004E2970 */
    void (*postMessage)(void *, int32_t message, int32_t a, int32_t tile,
        int32_t b, int32_t c); /* 004E0CF0 */
    void (*removeSpecial)(void *, int32_t building); /* 004C03D0 */
    void (*removeFootprint)(void *, int32_t building, int32_t x, int32_t y,
        int32_t width, int32_t height); /* 0047C2B0 */
    void (*clearFarmTiles)(void *, int32_t building, int32_t kind); /* 0043FD00 */
    void (*explosionCloud)(void *, int32_t x, int32_t y, int32_t size,
        int32_t mode); /* 0048C0E0 */
    void (*clearParts)(void *, int32_t building, int32_t mode); /* 004695D0 */
    void (*refreshWater)(void *, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1, int32_t mode); /* 00516F90 */
    void (*refreshCitizen)(void *, int32_t x0, int32_t y0, int32_t x1,
        int32_t y1); /* 005173A0 */
} BuildingAccessOperations;

typedef struct BuildingAccessContext {
    BuildingTypeRecord *buildings;
    const int32_t *highestId;     /* 0x0078D790 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    ScenarioPlayerRuntime *players;
    RoadAccessMap *access;
    const SpecialEntryMap *pyramid;
    AccessRepairMap *repair;
    SceneRouting *routes;
    MapSurfaceContext *surface;
    CityViewContext *view;
    uint32_t *eventPopup;         /* 0x00E950DC */
    uint32_t *removalUndo;        /* 0x00BC9694 */
    const BuildingAccessOperations *operations;
} BuildingAccessContext;

/* Native00458270 and00457AF0, with mandatory typed child boundaries above.
 * Binding them requires their real C children; no IL or fallback is supplied. */
void BuildingRemoveHighestSerial(BuildingAccessContext *c);
void BuildingUpdateKingdomAccess(BuildingAccessContext *c);
void SavedGameBindKingdomAccessStep(
    SavedGameInitializeOperations *ops, BuildingAccessContext *c);

/* Complete two-child native00430CD0. */
void CityViewFocusTile(CityViewContext *view, int32_t tile,
    int32_t *resultX, int32_t *resultY);
