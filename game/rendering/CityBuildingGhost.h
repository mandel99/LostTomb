#pragma once

#include "building/ConstructionPreview.h"
#include "map/ConstructionRoutes.h"
#include "population/FoodSupplyQuery.h"
#include "editor/Validation.h"
#include "rendering/ImageDraw.h"
#include "rendering/UpperSpriteDraw.h"
#include "runtime/CityView.h"

typedef struct GhostDefinition {
    int32_t size;
    uint32_t reserved04,imageGroup;
    int32_t imageOffset;
    uint32_t reserved10;
} GhostDefinition; /* Actual5D06DC,20-byte rows. */
typedef struct GhostImageGroup { int32_t firstImage; uint32_t reserved; }
    GhostImageGroup; /* ActualF55BB4,8-byte rows. */
typedef struct GhostMapObject { uint8_t reserved[24],state; }
    GhostMapObject; /* Actual D05720 pointer grid observes only BYTE+18. */
typedef struct GhostScreenOffset { int32_t x,y; } GhostScreenOffset;
typedef struct GhostDrawQueueEntry { int32_t image,x,y; uint32_t reserved; }
    GhostDrawQueueEntry; /* Actual70E140,16-byte rows. */

typedef struct GhostCall0 { void *context; void (*draw)(void *); } GhostCall0;
typedef struct GhostCall1 { void *context; void (*draw)(void *,int32_t); } GhostCall1;
typedef struct GhostCall2 { void *context; void (*draw)(void *,int32_t,int32_t); } GhostCall2;
typedef struct GhostCall3 { void *context; void (*draw)(void *,int32_t,int32_t,int32_t); } GhostCall3;
typedef struct GhostQuery1 { void *context; int32_t (*query)(void *,int32_t); } GhostQuery1;

/* Required genuine C providers for the listed Native children. Each context
 * is that provider's actual typed object/aggregate. No token is executed as a
 * code address, and a missing callback never draws or succeeds by default. */
typedef struct CityBuildingGhostOperations {
    GhostCall0 preview43d300,preview43d720,preview43e090;
    GhostCall0 preview441490,preview441f80,preview4bfcd0;
    GhostCall0 preview4debe0,preview4edbb0,preview541c00;
    GhostCall1 preview43df10,preview43f5b0,preview4c0f30,preview4c2f50;
    GhostCall2 preview43dd70;
    GhostCall3 bridgeProbe47f200;
    GhostQuery1 roadCanalImage51c460; /* full signed EAX:1/15/16/36/42 */
    GhostCall0 member40d870; /* actual receiver6FD5D8 */
    GhostCall0 member401420; /*6DE650*/
    GhostCall0 member416f90; /*6FD368*/
    GhostCall0 member5456e0; /*6F9320*/
    GhostCall0 member558b80; /*6F5648*/
    GhostCall0 member555e20; /*6DE9E0*/
    GhostCall0 member54f410; /*6E9188*/
    GhostCall0 member4e6610; /*6DE548*/
    void *keyboardContext;
    int16_t (*keyState)(void *,int32_t virtualKey); /* real GetAsyncKeyState */
} CityBuildingGhostOperations;

typedef struct CityBuildingGhostContext {
    const int32_t *tool,*native605994,*nativeE38dcc,*editor; /* 0x006059E8, 0x00605994, 0x00E38DCC */
    const uint8_t *placementByte; /* 0x00605A5C */
    uint8_t *specialTool; /* 0x006DE514, stored before all entry gates*/
    const int32_t *selectedTile,*tileX,*tileY; /* 0x00BCA300, 0x00BCA304, 0x00BCA308 */
    const int32_t *orientation,*viewOriginX,*viewOriginY,*mapOrigin; /* 0x00BCA2E0, 0x00BCA2E8, 0x00BCA2EC, 0x00BCA2D8 */
    const MapGridGeometry *geometry;
    const MapTerrainView *map;
    const int16_t *walkerIds; /* 0x00B350DC, signed WORD walker grid*/
    const uint8_t *propertyFlags,*tileDirection; /* 0x00B285CC, 0x00ADC36C */
    const int32_t *imageIds; /* 0x00B7482C, DWORD grid */
    const GhostMapObject *const *objects; /*0x00D05720 pointer grid*/
    const ConstructionCommitCity *cities; /*same actual0x00EA1870,49D8 bank*/
    const ConstructionPreviewCity *previewCities; /*same bank,+4600 view*/
    const uint32_t *currentPlayer;
    const ConstructionRequirements *requirements; /*0x006059B4..CF DWORDs*/
    const uint32_t *terrainRuleToken; /* 0x00605A48, DWORD; zero or405B40/60/80*/
    ConstructionTerrainRule terrainPredicate; /*actual C body for selected token*/
    const int32_t *native6059e4,*nativeBc9724,*native605a28,*native576144,*native705c6c;
    int32_t *variant; /* 0x00BC9714, native R-key toggle stores a DWORD*/
    BridgePlacementState *bridge; /* 0x00BC96F4 */
    const GhostDefinition *definitions;
    const GhostImageGroup *imageGroups;
    const int32_t *footprintCounts; /* 0x005CFCD4, DWORD counts indexed by size*/
    const int32_t (*footprintOffsets)[36]; /* 0x005CFE10, 4x144 bytes */
    const GhostScreenOffset *screenOffsets; /* 0x005CFCF0, 8-byte rows */
    const int32_t *halfHeight,*bridgeHeight,*halfWidth; /* 0x0070E44C, 0x0070E448, 0x0070E45C */
    const int32_t *groupF56c94,*groupF56c34,*groupF56b84,*groupF56c44,*groupF56be4;
    const int32_t *groupF56d34,*groupF564dc,*groupF56764,*groupF56544,*groupF56b24;
    const int32_t *groupF56d54,*groupF56d5c,*groupF56d64,*groupF566ac,*groupF566b4,*groupF5653c;
    uint16_t *tint; /* 0x0070E120, WORD, aliases image context tint*/
    uint32_t *drawCount; /* 0x0070E13C, DWORD */
    GhostDrawQueueEntry *drawQueue;
    ImageDrawContext *images;
    const UpperSpriteDrawContext *upper;
    const CityViewContext *view;
    const ConstructionRouteQueries *routes;
    MapSurfaceContext *surface;
    const MapImageContext *imageMatch;
    MapAreaCursor *area;
    const FoodSupplyQueryContext *food;
    OccupancyState *occupancy;
    const EditorTerrainKindContext *editorTerrain;
    const CityBuildingGhostOperations *operations;
} CityBuildingGhostContext;

enum CityBuildingGhostStatus {
    BuildingGhostReady,
    BuildingGhostMissingProvider,
    BuildingGhostUnknownTerrainRule
};
typedef struct CityBuildingGhostResult {
    enum CityBuildingGhostStatus status;
    uint32_t pendingAddress; /* diagnostic only, never executed */
} CityBuildingGhostResult;

/* Whole43B630 C control/data algorithm. Logical Native result is void; result
 * reports binding availability only. Supply ordinary real game geometry:
 * orientation0/2/4/6, size0..6, valid bordered grids and actual queue capacity.
 * No stack garbage input or synthetic unsupported-orientation output exists.
 * Every context aliases the same live map/image/scalar state. */
CityBuildingGhostResult CityBuildingGhostSupport(
    const CityBuildingGhostContext *);
CityBuildingGhostResult CityBuildingGhost(
    const CityBuildingGhostContext *);

/* Host must preflight the active tool before entering the void city renderer.
 * A pending provider is an integration stop, not a successful empty footprint.
 * Rejected unsupported bindings do not execute the Native controller. */
