#pragma once

#include "ui/UiTextLayout.h"
#include "ui/PanelBlocks.h"
#include "runtime/CityView.h"
#include "walker/RecordQueries.h"
#include "scenario/ScenarioInitCustom.h"
#include "building/TypeQueries.h"
#include "building/ModelTypes.h"
#include "ui/DebugBuildingTypes.h"

typedef struct DebugInfoText {
    const UiTextLayoutContext *ui;
    const BitmapTextCenteredNativeContext *centered;
    const BitmapFont *smallFont;
    const int32_t *smallImage, *normalImage, *originX, *originY; /* 0x00F56F84, 0x00F56F8C, 0x00E38DA8, 0x00E38DA4 */
    const PanelBlocksContext *panel;
} DebugInfoText;

typedef struct DebugEvolutionContext {
    const DebugInfoText *text;
    const int32_t *enabled, *tick, *day, *month, *year; /* 0x0078D7DC, 0x0078D7CC, 0x0078D7C4, 0x0078D7C0, 0x0078D7BC */
    const int32_t *buildingBound, *buildingsEver; /* 0x0078D790, 0x0078D78C */
    const int32_t *connectionCount, *totalConnections, *error; /* 0x0078D7E8, 0x0078D794, 0x0078D7E0 */
    const int32_t *routings, *barbarians; /* 0x00EADFD4, 0x00EADFD8 */
} DebugEvolutionContext;

typedef struct DebugWalkerContext {
    const DebugInfoText *text;
    const int32_t *enabled, *count, *ever; /* 0x0078D7D4, 0x00D056F4, 0x00BCD5F0 */
    int32_t *selectedGrid, *watched; /* 0x00BCA2C4, 0x00F535CC */
    const int16_t *walkerHeads, *routeSlots; /* 0x00B350DC */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8, two thousand native records */
    const CityViewContext *city;
    CityPixelHit *hit;
    const int32_t *mouseX, *mouseY;
} DebugWalkerContext;

typedef union DebugCityPlayer {
    ScenarioPlayerRuntime scenario;
    HousePopulationPlayerMetrics houses;
    struct {
        uint8_t reserved00[2], active;
        uint8_t reserved03[0x24-3];
        int32_t population;
        uint8_t reserved28[0x34-0x28];
        int32_t capacity, spareCapacity;
        uint8_t reserved3c[0x26dc-0x3c];
        int32_t births, deaths;
        uint8_t reserved26e4[0x4460-0x26e4];
        int16_t docks[10];
        uint8_t reserved4474[0x4594-0x4474];
        int32_t nativesRestless;
        uint8_t reserved4598[4];
        int32_t mission;
        uint8_t reserved45a0[0x46a4-0x45a0];
        int32_t wineSources;
        uint8_t reserved46a8[0x49d8-0x46a8];
    };
} DebugCityPlayer;

typedef struct DebugCityContext {
    const DebugInfoText *text;
    const int32_t *enabled, *currentPlayer, *highestBuilding; /* 0x00EA181C, 0x00EAAC28 */
    DebugCityPlayer *players; /* 0x00EA1870, native indices 0..8 */
    const BuildingTypeRecord *buildings;
    const int32_t *dockCount, *orientation, *mapStyle; /* 0x00705C1C, 0x00BCA2E0, 0x00E94E0C */
    const int32_t *wasInInt, *wasInSet, *alertCount, *lastAlert; /* 0x00F55BA0, 0x00F55B9C, 0x00E951D8, 0x00E951D4 */
    const int32_t *removedTiles, *test1, *test2, *test3, *test4; /* 0x00F535BC, 0x00D3B490, 0x00D3B480, 0x00D3B470, 0x00D3B460 */
    const int32_t *mouseX, *mouseY, *mouseMovement; /* 0x00E38E34, 0x00E38E30, 0x00E38E40 */
    const int32_t *sidebarX, *buildingInProgress; /* 0x00F53F64, 0x006059E4 */
} DebugCityContext;

typedef struct DebugBuildingContext {
    const DebugInfoText *text;
    const int32_t *enabled; /* 0x0078D7D8 */
    const int32_t *mouseX, *mouseY;
    const int32_t *gridOverlay; /* 0x00E38E94 */
    const CityViewContext *city;
    CityPixelHit *hit;
    int32_t *selectedGrid; /* 0x00BCA2C4 */
    const int16_t *buildingIds, *undoIds; /* 0x00B4E6FC, 0x00BA746C */
    const DebugBuilding *buildings, *undoBuildings; /* 0x007999D8, 0x00BA7888 */
    const HouseModel *models; /* 0x0070CDCC */
    const int32_t *undoReady, *undoAvailable, *undoCount, *directionDeltas; /* 0x00BC968C, 0x00BC9694, 0x00BC95F0, 0x005F80FC */
    const int8_t *waterRouting; /* 0x00ED4140 */
    const uint8_t *redraw; /* 0x00E38DC9 */
} DebugBuildingContext;

/* Native00534DF0/00536120. All font/text/glyph/panel slots must be shared
 * native state. No snapshot counters or substitute drawing methods. */
void DebugEvolutionDraw(const DebugEvolutionContext *context);
void DebugWalkerDraw(const DebugWalkerContext *context);
void DebugCityDraw(const DebugCityContext *context);
void DebugBuildingDraw(const DebugBuildingContext *context);
