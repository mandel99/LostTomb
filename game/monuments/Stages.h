#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "assets/SpriteLibraries.h"
#include "walker/RecordQueries.h"
#include "monuments/PyramidWorkQueries.h"
#include "building/TypeQueries.h"
#include "monuments/PyramidTileQuery.h"
#include "rendering/MonumentSpotAnimation.h"

typedef struct PyramidCompletionOperations {
    void *userData;
    uint8_t (*hasComplexTemple)(void *userData, int32_t size);
    int32_t (*complexTempleFreeTile)(void *userData,
        const BuildingTypeRecord *main, int32_t size);
} PyramidCompletionOperations;

bool PyramidIsComplete(const BuildingTypeRecord *buildings,
    int32_t buildingId, const PyramidCompletionOperations *operations);

typedef struct MonumentCoordinateTables {
    const int32_t *styleOneHeights;
    const int32_t *regularOrientations;
    const int32_t *styleFiveOrientations;
    const int32_t *regularOffsets;
    const int32_t *styleThreeOffsets;
    const int32_t *mainPartOffsets;
} MonumentCoordinateTables;


typedef struct MonumentLayoutPair {
    int32_t leftPart;
    int32_t rightPart;
} MonumentLayoutPair;

typedef struct PyramidWorkSegment {
    int32_t low;
    int32_t descendingEnd;
    int32_t ascendingStart;
    int32_t high;
} PyramidWorkSegment;





void MonumentPartCoordinates(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t step,
    int32_t pyramidStyle, int32_t tilePixelWidth,
    int32_t tilePixelHeight, int32_t viewOrientation,
    const MonumentCoordinateTables *tables, int32_t *x, int32_t *y);

typedef struct MonumentBuilding {
    int32_t x;
    int32_t y;
    int16_t type;
    int16_t subtype;
    int16_t roadAccessX;
    int16_t roadAccessY;
    uint16_t createdSequence;
    int32_t stage;
    int32_t citySlot;
    int32_t workFlags;
    uint8_t isMainPart;
    uint8_t completionShown;
    uint8_t builtParts[16];
    int32_t tombStage;
    int32_t tombRemainingWork[3];
    int32_t tombWorkerId;
    int32_t tombChamberKind;
    int32_t tombNeighbourOffsets[6];
    uint8_t tombCanTakeWorkers;
    uint8_t tombCompleted;
    int32_t tombStock;
} MonumentBuilding;

/* The native building record (0x007999D8, stride 0x108) as the monument
   stage owners read it. Different monuments reuse the same offsets: the
   library and lighthouse main-part mark and the royal tomb stage at +0x60,
   the work flags and the tomb worker gate at +0x64, and the Abu Simbel
   built-part bytes from +0x61. A completed royal tomb sets its stage +0x58. */
typedef struct MonumentStageBuilding {
    uint8_t reserved00[6];
    int16_t x;                             /* +0x06 */
    int16_t y;                             /* +0x08 */
    uint8_t reserved0a[6];
    int16_t type;                          /* +0x10 */
    int16_t subtype;                       /* +0x12 */
    uint8_t reserved14[2];
    uint16_t createdSequence;             /* +0x16 */
    uint8_t reserved18[0x26 - 0x18];
    int16_t roadAccessX;                 /* +0x26 */
    int16_t roadAccessY;                 /* +0x28 */
    uint8_t reserved2a[0x54 - 0x2a];
    int32_t citySlot;                     /* +0x54, the Abu Simbel stage */
    union { int32_t stage; int32_t tombCompleted; }; /* +0x58 */
    int32_t tombWorkerId;                /* +0x5C */
    union {
        struct {
            union { int32_t isMainPart; int32_t tombStage; };   /* +0x60 */
            union { int32_t workFlags; int32_t tombCanTakeWorkers; };
            union { int32_t tombChamberKind; uint8_t completionShown; };
            int32_t tombNeighbourOffsets[6]; /* +0x6C */
        };
        struct { uint8_t builtPartsNative60; uint8_t builtParts[12]; };
    };
    /* +0x84, stages 1..3: the tomb work tables from 0x005BE508 list only
       stages 1..3, the readers (0x004223F0, work ticks from 0x004233F0)
       index it after matching such a stage, and the constructors and the
       preview defaults write three words. +0x90 is the part view. */
    int32_t tombRemainingWork[3];
    uint8_t reserved90[4];
    uint8_t reserved94[4];
    int32_t tombStock;                    /* +0x98 */
    uint8_t reserved9c;
    uint8_t tombCompletionShown;         /* +0x9D */
    uint8_t reserved9e[0x108 - 0x9e];
} MonumentStageBuilding;
_Static_assert(sizeof(MonumentStageBuilding) == 0x108 &&
    offsetof(MonumentStageBuilding, stage) == 0x58 &&
    offsetof(MonumentStageBuilding, workFlags) == 0x64 &&
    offsetof(MonumentStageBuilding, completionShown) == 0x68 &&
    offsetof(MonumentStageBuilding, builtParts) == 0x61 &&
    offsetof(MonumentStageBuilding, tombNeighbourOffsets) == 0x6C &&
    offsetof(MonumentStageBuilding, tombRemainingWork) == 0x84,
    "native monument building record offsets");

/* One 0x34-byte part record of a monument object, kept from object +0x54
   (library 0x006FD62C, caesareum 0x006FD3BC, lighthouse 0x006DE59C, Abu
   Simbel 0x006DE6A4): the square part size and its kind. */
typedef struct MonumentPartDesc {
    int32_t size;
    int32_t kind;
    uint8_t reserved08[0x2c];
} MonumentPartDesc;
_Static_assert(sizeof(MonumentPartDesc) == 0x34,
    "native monument part record stride");

/* One 0x34-byte part record of a royal tomb object, kept from object
   +0x1E5C; the square part size is at +8. */
typedef struct RoyalTombPartDesc {
    int32_t reserved00[2];
    int32_t size;
    uint8_t reserved0c[0x28];
} RoyalTombPartDesc;
_Static_assert(sizeof(RoyalTombPartDesc) == 0x34,
    "native royal tomb part record stride");

/* One 16-byte native monument work spot row (royal tombs from 0x005BE508,
   three rows per chamber table). */
typedef struct MonumentWorkEntry {
    int32_t stage;
    int32_t walkerType;
    MonumentSpotAnimation *spot;
    int32_t reserved;
} MonumentWorkEntry;

typedef struct MonumentMenuOption {
    uint32_t words[4];
} MonumentMenuOption;

typedef uint8_t (*MonumentCheckBuildingWork)(
    void *object, int32_t buildingId, int32_t walkerId, uint8_t assign);
typedef int32_t (*MonumentExistingProgress)(
    void *object, int32_t buildingId, int32_t mode);
typedef int32_t (*RoyalTombChamberCount)(void *object);
typedef uint8_t (*RoyalTombHasWorker)(
    void *object, int32_t buildingId);

uint8_t MonumentMenuOptionAllowed(
    uint32_t phase, MonumentMenuOption option);

typedef struct MonumentSpotAssignment {
    uint8_t reserved00[0x12];
    int16_t walkerId;
    uint8_t actionState;
} MonumentSpotAssignment;

/* Native obelisk work spot tables: 0x00586B08 (small, 10 spots) and
   0x0058FE48 (large, 18 spots), 0x10 bytes per spot. */
typedef struct ObeliskWorkSpot {
    int32_t reserved00;
    int32_t walkerType;
    const MonumentSpotAssignment *assignment;
    int32_t initialWorkRemaining;
} ObeliskWorkSpot;

/* One 0x34-byte part definition of a monument object; the library object
   0x006FD5D8 keeps them from +0x54. */
typedef struct LibraryEntranceDefinition {
    int32_t width;
    uint8_t reserved04[0x30];
} LibraryEntranceDefinition;
_Static_assert(sizeof(LibraryEntranceDefinition) == 0x34,
    "native monument part definition stride");

typedef void (*MonumentImageFunction)(
    void *userData, void *object, int32_t buildingId);
typedef void (*MonumentSpotTickFunction)(
    void *userData, int32_t buildingId, int32_t walkerId, uint8_t doneAction);
typedef void (*MonumentWorkTileFunction)(void *userData, void *object,
    int32_t buildingId, int32_t *x, int32_t *y);
typedef uint8_t (*VictoryFunction)(void *userData);
typedef int32_t (*TombProgressFunction)(
    void *userData, void *object, int32_t buildingId, int32_t mode);
typedef int32_t (*ObjectCountFunction)(void *userData, void *object);

/* The monument objects' virtual methods (updateImage +0x18, getWorkTile
   +0x20, objectChamberCount +0x38, objectPartCount +0x3C) take the
   object as their receiver; the royal tomb owners call the 0x005468D0 image
   update and the four progress getters directly. */
typedef struct MonumentStageContext {
    MonumentStageBuilding *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const MonumentPartDesc *caesareumParts; /* 0x006FD3BC */
    const MonumentPartDesc *lighthouseParts; /* 0x006DE59C */
    const uint8_t *abuSimbelStageTable; /* 0x0056F348 */
    MonumentWorkEntry *tombWorkEntries; /* 0x005BE508 */
    const MonumentAnimScript *scripts; /* 0x005BE9B8 */
    int32_t scriptCount;
    CrtRandom *random; /* 0x00604950 */
    void *smallTombObject; /* 0x006F9320 */
    void *mediumTombObject; /* 0x006F5648 */
    void *largeTombObject; /* 0x006DE9E0 */
    void *grandTombObject; /* 0x006E9188 */
    MonumentImageFunction updateImage;
    MonumentSpotTickFunction caesareumSpotTick; /* 0x00420E20 */
    MonumentSpotTickFunction librarySpotTick; /* 0x004207E0 */
    MonumentSpotTickFunction lighthouseSpotTick; /* 0x00421120 */
    MonumentWorkTileFunction getWorkTile;
    VictoryFunction victoryGoalsReached; /* 0x004EA930 */
    TombProgressFunction smallTombProgress; /* 0x00545740 */
    TombProgressFunction mediumTombProgress; /* 0x00558BE0 */
    TombProgressFunction largeTombProgress; /* 0x00555E80 */
    TombProgressFunction grandTombProgress; /* 0x0054F470 */
    ObjectCountFunction objectPartCount;
    ObjectCountFunction objectChamberCount;
    void *userData;
} MonumentStageContext;

/* The native stage owners compute the main part inline from the subtype. */
static inline int32_t MonumentStageMainPart(
    const MonumentStageContext *context, int32_t buildingId)
{ return buildingId - context->buildings[buildingId].subtype; }

void RoyalTombWorkTableTick(MonumentStageContext *context,
    int32_t table, int32_t buildingId, int32_t walkerId,
    uint8_t nextAction);

void RoyalTombWorkTable00Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable01Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable02Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable03Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable04Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable05Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable06Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable07Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable08Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable09Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable10Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable11Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable12Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable13Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable14Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable15Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable16Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable17Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable18Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable19Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable20Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable21Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable22Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable23Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);
void RoyalTombWorkTable24Tick(
    MonumentStageContext *context, int32_t buildingId,
    int32_t walkerId, uint8_t nextAction);

/* The state an assignment row's pointer reaches: a spot is free while no
   walker holds it and work remains. */
typedef struct MonumentWorkSpot {
    uint8_t reserved00[12];
    int32_t workRemaining;
    uint8_t reserved10[2];
    int16_t walkerId;
} MonumentWorkSpot;

typedef struct SphinxAssignment {
    int32_t monumentId;
    int32_t workerType;
    const uint8_t *building;
    int32_t reserved;
} SphinxAssignment;

typedef struct MonumentWorkAssignment {
    int32_t monumentId;
    int32_t workerType;
    const uint8_t *building;
    int32_t reserved;
} MonumentWorkAssignment;

int32_t PyramidLevelStageNext(int32_t stage);
int32_t LibrarySpotTableVariant(int32_t animationCounter);
void LibrarySpotTableSetVariant(int32_t buildingVariant,
    int32_t *activeVariant, uint32_t destination[888],
    const uint32_t standardSource[888],
    const uint32_t alternateSource[888]);

int32_t MonumentFindLayoutPair(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs);
int32_t PyramidNextWorkPiece(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, const PyramidWorkSegment segments[6]);
int32_t PyramidFindPairedWorkPiece(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs,
    const int32_t *frontierParts, int32_t frontierCount,
    uint8_t *secondSide);
uint8_t PyramidPartIsPairSecond(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs,
    const int32_t *frontierParts, int32_t frontierCount);
int32_t PyramidPairWaitingMason(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const MonumentLayoutPair *regularPairs,
    const MonumentLayoutPair *styleFivePairs,
    const int32_t *frontierParts, int32_t frontierCount);

int32_t PyramidTileStorageCapacity(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    const int16_t *buildingIdGrid, uint32_t cell, uint32_t pyramidStyle,
    const PyramidSpecialStageTable *regularTables,
    const PyramidSpecialStageTable *styleFiveTables);
void CitySetMonumentBuildingId(
    int32_t *monumentBuildingIds, int32_t buildingId, int32_t slot);
void CityClearMonumentBuildingId(
    int32_t *monumentBuildingIds, int32_t ignoredBuildingId, int32_t slot);
int32_t CityFindMonumentSlot(
    const int32_t monumentBuildingIds[3], int32_t buildingId);
void MonumentSpotAttachFigure(
    MonumentSpotAssignment *spot,
    const WalkerQueryRecord *walkers, int32_t walkerId);
void ObeliskCountAssignedWalkers(int32_t walkerType,
    int32_t *count, int32_t buildingId, const BuildingTypeRecord *buildings,
    const ObeliskWorkSpot *smallSpots,
    const ObeliskWorkSpot *largeSpots);
uint8_t MonumentEntranceOffset6Minus8(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t *x, int32_t *y);
uint8_t LibraryWorkTile(
    const BuildingTypeRecord *buildings,
    const LibraryEntranceDefinition *definitions,
    int32_t buildingId, int32_t *x, int32_t *y);
uint8_t LighthouseWorkTile(
    const BuildingTypeRecord *buildings,
    int32_t buildingId, int32_t *x, int32_t *y);
uint8_t CaesareumWorkTile(
    const BuildingTypeRecord *buildings,
    int32_t mapViewOrientation, int32_t buildingId,
    int32_t *x, int32_t *y);
void SphinxCountAssigned(
    const SphinxAssignment assignments[22], int32_t workerType,
    int32_t *count);
uint8_t SphinxHasFreeSpotForType(
    const SphinxAssignment assignments[22],
    int32_t currentMonumentId, int32_t workerType);
uint8_t SunTempleHasFreeSpotForType(
    const MonumentWorkAssignment assignments[13],
    int32_t currentMonumentId, int32_t workerType);
uint8_t LibraryHasFreeSpotForType(
    const MonumentWorkAssignment assignments[27],
    int32_t currentMonumentId, int32_t workerType);
uint8_t AbuSimbelHasFreeSpotForType(
    const MonumentWorkAssignment assignments[56],
    int32_t currentMonumentId, int32_t workerType);
uint8_t CaesareumHasFreeSpotForType(
    const MonumentWorkAssignment assignments[27],
    int32_t currentMonumentId, int32_t workerType);
uint8_t LighthouseHasFreeSpotForType(
    const MonumentWorkAssignment assignments[15],
    int32_t currentMonumentId, int32_t workerType);
int32_t SunTempleFindWorkForWalker(
    const MonumentWorkAssignment assignments[13],
    const BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId,
    int32_t walkerId);
int32_t LibraryFindWorkForWalker(
    const MonumentWorkAssignment assignments[27],
    const BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId,
    int32_t walkerId);
int32_t AbuSimbelFindWorkForWalker(
    const MonumentWorkAssignment assignments[56],
    const BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId,
    int32_t walkerId);
int32_t CaesareumFindWorkForWalker(
    const MonumentWorkAssignment assignments[27],
    const BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId,
    int32_t walkerId);
int32_t LighthouseFindWorkForWalker(
    const MonumentWorkAssignment assignments[15],
    const BuildingTypeRecord *buildings,
    const WalkerQueryRecord *walkers, int32_t buildingId,
    int32_t walkerId);
int32_t LibraryFindBuildingForWalker(
    void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t x, int32_t y, int32_t walkerId,
    MonumentCheckBuildingWork checkWork);
int32_t CaesareumFindBuildingForWalker(
    void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t x, int32_t y, int32_t walkerId,
    MonumentCheckBuildingWork checkWork);
int32_t LighthouseFindBuildingForWalker(
    void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t x, int32_t y, int32_t walkerId,
    MonumentCheckBuildingWork checkWork);
uint8_t MonumentObjectHasIncomplete(
    void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingType, int32_t buildingCount,
    MonumentExistingProgress progress);
uint8_t RoyalTombIsIdle(
    void *object,
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t buildingId, RoyalTombChamberCount chamberCount,
    RoyalTombHasWorker hasWorker);
uint8_t MonumentResourceUnavailable(
    const int32_t *availableAmounts, const int32_t *blockedResources,
    int32_t resource, int32_t requiredAmount);
uint8_t MonumentResourcesComplete(
    const int32_t *storedAmounts, const int32_t *requiredAmounts);
uint8_t MonumentResourcesCompleteThunk(
    const int32_t *storedAmounts, const int32_t *requiredAmounts);

void CaesareumWalkerWorkTick(MonumentStageContext *context,
    void *object, int32_t buildingId, int32_t walkerId, uint8_t doneAction);
void LibraryWalkerWorkTick(MonumentStageContext *context,
    void *object, int32_t buildingId, int32_t walkerId, uint8_t doneAction);
void LighthouseWalkerWorkTick(MonumentStageContext *context,
    void *object, int32_t buildingId, int32_t walkerId, uint8_t doneAction);
void LibrarySetCompleted(MonumentStageContext *context,
    void *object, int32_t buildingId);
void LighthouseCompleteInstant(MonumentStageContext *context,
    void *object, int32_t buildingId);
void LibraryAdvanceStage(MonumentStageContext *context,
    void *object, int32_t buildingId);
void SunTempleAdvanceStage(MonumentStageContext *context,
    void *object, int32_t buildingId);
void AbuSimbelAdvanceStage(MonumentStageContext *context,
    void *object, int32_t buildingId);
void CaesareumAdvanceStage(MonumentStageContext *context,
    void *object, int32_t buildingId);
void LighthouseAdvanceStage(MonumentStageContext *context,
    void *object, int32_t buildingId);
void RoyalTombPartCheckStageDone(
    MonumentStageContext *context, int32_t buildingId);
void RoyalTombWalkerWorkTick(MonumentStageContext *context,
    void *object, int32_t buildingId, int32_t walkerId, uint8_t nextAction);
void RoyalTombPartAdvanceStage(MonumentStageContext *context,
    void *object, int32_t buildingId, int32_t partCount);
void RoyalTombSetCompleted(MonumentStageContext *context,
    void *object, int32_t buildingId);
void RoyalTombUpdatePartImages(MonumentStageContext *context,
    void *object, int32_t buildingId);
void SmallRoyalTombPartAdvance(MonumentStageContext *context,
    void *object, int32_t buildingId);
void MediumRoyalTombPartAdvance(MonumentStageContext *context,
    void *object, int32_t buildingId);
void LargeRoyalTombPartAdvance(MonumentStageContext *context,
    void *object, int32_t buildingId);
void GrandRoyalTombPartAdvance(MonumentStageContext *context,
    void *object, int32_t buildingId);

/* Shared4E6070 loop, with the actual selected type WORD passed directly.
 * Immutable metadata views retain pointers into the real mutable slots. */
void ObeliskCountAssignedForType(int32_t walkerType,
    int32_t *count,int32_t buildingType,
    const ObeliskWorkSpot *smallSpots,const ObeliskWorkSpot *largeSpots);
