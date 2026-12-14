#pragma once

#include "building/Allocation.h"
#include "building/TempleImages.h"
#include "commerce/ResourceSupply.h"
#include "core/CrtRandom.h"
#include "core/RingQueue.h"
#include "map/TerrainQueries.h"
#include "map/VenueTiles.h"
#include "monuments/ImageUpdates.h"
#include "monuments/MausoleumImages.h"
#include "monuments/PyramidImages.h"
#include "rendering/MonumentSpotAnimation.h"
#include "ui/ConstructionInput.h"

/* Native player record view. These fields share the scenario/player backing
 * store; this is not a second collection of construction state. */
typedef struct ConstructionCity {
    uint8_t native0000[0x2788];
    int16_t palaceX, palaceY;
    int32_t palaceGridOffset, palaceBuildingId;
    uint8_t native2794[0x433a-0x2794];
    int16_t sphinxStage;
    uint8_t native433c[0x4486-0x433c];
    int16_t palacePlaced;
    uint8_t native4488[0x44a4-0x4488];
    int16_t recruiterX, recruiterY;
    int32_t recruiterGridOffset, recruiterBuildingId;
    uint8_t native44b0[0x45f4-0x44b0];
    int16_t distributionCenterX, distributionCenterY;
    int32_t distributionCenterGridOffset, distributionCenterBuildingId;
    int32_t distributionCenterPlaced;
    uint8_t native4604[0x472c-0x4604];
    int32_t templeComplexBuildingId;
    uint8_t native4730[0x4814-0x4730];
    int16_t festivalSquarePlaced;
    uint8_t native4816[0x499c-0x4816];
    int32_t mansionPlaced;
    uint8_t native49a0[0x49d0-0x49a0];
    int32_t militaryAcademyPlaced;
    uint8_t native49d4[4];
} ConstructionCity;

typedef struct ConstructionFormation {
    uint8_t native00[2], legionId, native03;
    int16_t walkerType;
    uint8_t native06[0x7a-6];
    int16_t experience;
    uint8_t native7c[0x90-0x7c];
} ConstructionFormation;

typedef union ConstructionDword {
    uint32_t value;
    struct { uint16_t low, high; } words;
    struct { uint8_t low, upper[3]; } bytes;
} ConstructionDword;

typedef struct ConstructionSavedLegion {
    ConstructionDword legionId, experience, troopCount;
} ConstructionSavedLegion;

_Static_assert(sizeof(ConstructionCity)==0x49d8 &&
    offsetof(ConstructionCity,palaceX)==0x2788 &&
    offsetof(ConstructionCity,sphinxStage)==0x433a &&
    offsetof(ConstructionCity,palacePlaced)==0x4486 &&
    offsetof(ConstructionCity,recruiterX)==0x44a4 &&
    offsetof(ConstructionCity,distributionCenterX)==0x45f4 &&
    offsetof(ConstructionCity,templeComplexBuildingId)==0x472c &&
    offsetof(ConstructionCity,festivalSquarePlaced)==0x4814 &&
    offsetof(ConstructionCity,mansionPlaced)==0x499c &&
    offsetof(ConstructionCity,militaryAcademyPlaced)==0x49d0,
    "native construction player fields");
_Static_assert(sizeof(ConstructionFormation)==0x90 &&
    offsetof(ConstructionFormation,walkerType)==4 &&
    offsetof(ConstructionFormation,experience)==0x7a &&
    sizeof(ConstructionSavedLegion)==12,
    "native construction fort and saved legion records");

/* Required native children without a clean owner. Each placement callback
 * owns the corresponding monument receiver; no substitute rendering is implied.
 * Storage/queue results are byte results in this caller, not full EAX APIs. */
typedef struct ConstructionLoadOperations {
    void *userData;
    void (*farmUpdateImage)(void *,int32_t building,uint32_t isFarm); /*00488E60*/
    uint8_t (*storageAllocate)(void *,int32_t building); /*0046B100*/
    void (*templeComplexCreate)(void *,int32_t building,int32_t x,int32_t y,
        uint32_t owner,int32_t kind,uint32_t creating); /*004C3420*/
    uint8_t (*ferryQueueAllocate)(void *,uint32_t building); /*0046EFD0*/
    void (*waterDetermineOrientationSize2)(void *,int32_t x,int32_t y,
        int32_t rotateWithView,int32_t waterLift); /*0047CC70*/
    int32_t (*legionCreate)(void *,int32_t building); /*004B6E10*/
    void (*legionAddSoldiers)(void *,int32_t count,int32_t formation,
        int32_t x,int32_t y); /*00472790*/
    void (*sphinxCreate)(void *,int32_t building); /*004F4F80*/
    void (*obeliskCreate)(void *,int32_t building); /*004E57F0*/
    void (*obeliskUpdateImage)(void *,int32_t building,int32_t x,int32_t y); /*004E5840*/
    void (*sunTempleCreate)(void *,int32_t x,int32_t y,uint32_t building); /*005417B0*/
    void (*abuSimbelPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*004015A0*/
    void (*libraryPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*0040DA90*/
    void (*caesareumPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*00417180*/
    void (*smallTombPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*00545C30*/
    void (*mediumTombPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*00559130*/
    void (*largeTombPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*00556480*/
    void (*grandTombPlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*0054FBA0*/
    void (*lighthousePlace)(void *,int32_t x,int32_t y,int32_t building,bool skip); /*004E6840*/
    void (*mausoleumPlace)(void *,int32_t x,int32_t y,int32_t building,uint8_t mode); /*004DF9D0*/
    void (*pyramidCreateParts)(void *,uint32_t owner,int32_t x,int32_t y,
        uint32_t size,int32_t building); /*004EE780*/
    void (*clearBuildingRectangle)(void *,int32_t building,int32_t x,int32_t y,
        int32_t width,int32_t height); /*0047C2B0*/
    /* Shared provider group; NULL retains userData for existing adapters. */
    void *supportUserData;
} ConstructionLoadOperations;

typedef struct ConstructionLoadContext {
    MapSurfaceContext *surface;
    ConstructionCity *cities; /* 0x00EA1870, player records */
    ConstructionFormation *formations;
    const BuildingImageProperty *properties; /* 0x005D06DC, stride 0x14 */
    const uint32_t *currentPlayer;
    const uint32_t *waterOrientation,*waterImageOffset;
    uint32_t *dockCount,*warshipWharfCount;
    int32_t *ferryState,*firstFerry;
    ConstructionSavedLegion *savedLegions; /*three rows*/
    uint32_t *monumentSelections; /*six contiguous DWORDs, native6059D4*/
    const char *const *templeScripts;
    FerryQueueRecord *ferryQueues; /* 0x00EAAF68 */
    BuildingAllocationContext *allocation;
    MapBuildingTilesContext *buildingTiles;
    const HouseImageData *houseImages;
    VenueTileContext *venueTiles;
    WaterOrientationMap *waterOrientationMap;
    BuildingFootprintMap *waterFootprint;
    WaterLiftImageState *waterLiftImages;
    MapAreaCursor *terrainCursor;
    const ResourceAvailabilityContext *resources;
    const SpriteLibraryLoadContext *libraries;
    const char *const (*sphinxStageNames)[3];
    const char *sphinxFixedLibrary;
    TempleImageContext *templeImages;
    PyramidImageContext *pyramidImages;
    MausoleumImageContext *mausoleumImages;
    MonumentImageContext *monumentImages[RotatedMonumentCount];
    MonumentImageContext *sunTempleImages;
    const MonumentAnimationRegistry *animations;
    const MonumentAnimScript *animationScripts;
    int32_t animationScriptCount;
    CrtRandom *random; /* 0x00604950 */
    const ConstructionInputContext *cancel; /* 0x00405BA0 cells */
    const ConstructionLoadOperations *operations;
} ConstructionLoadContext;

/*00470990. All contexts and children selected by the native kind/path are
 * required. Construction/player/surface views must alias the same live state. */
void BuildingConstructionAddToMap(ConstructionLoadContext *c,
    uint32_t owner,int32_t kind,int32_t building,int32_t x,int32_t y,
    int32_t size,uint32_t creating,uint32_t mode);
