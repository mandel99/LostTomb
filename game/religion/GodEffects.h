#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/Lifecycle.h"
#include "building/TypeQueries.h"
#include "core/CrtRandom.h"
#include "runtime/DigitalSoundStream.h"
#include "ui/CityUndoLive.h"
#include "map/BuildingAccessQueries.h"
#include "map/SurfaceTiles.h"
#include "map/TerrainQueries.h"
#include "monuments/ProgressReports.h"
#include "population/Migration.h"
#include "runtime/RandomGenerator.h"
#include "scenario/TutorialComplete.h"
#include "walker/Create.h"
#include "map/RoadAccess.h"
#include "religion/BastBlessing.h"
#include "religion/BuildingTypes.h"
#include "ui/CityMessagePublish.h"
#include "walker/TileChain.h"

/* Typed views of native records (generated; offsets checked with tools/disasm.py). */
typedef struct GodEffectBuilding {
    uint8_t state;
    uint8_t owner;
    uint8_t reserved002[0x1];
    uint8_t size;
    uint8_t reserved004[0x1];
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved00a[0x2];
    int32_t gridOffset;
    int16_t type;
    int16_t subtype;
    int16_t loadsStored;
    uint8_t reserved016[0x6];
    int16_t housePopulation;
    uint8_t reserved01e[0xc];
    int16_t celebrantWalkerId;
    uint8_t reserved02c[0x2];
    int16_t frogWalkerId;
    uint8_t reserved030[0x4];
    uint8_t patrolCycle;
    uint8_t reserved035[0x5];
    int16_t nextPart;
    uint8_t reserved03c[0x4];
    int16_t numWorkers;
    uint8_t reserved042[0x12];
    uint8_t pyramidVariant;
    uint8_t pyramidWorkPhase;
    uint8_t reserved056[0x31];
    uint8_t houseIsSick;
    uint8_t reserved088[0x39];
    uint8_t storageSlot;
    uint8_t reserved0c2[0x26];
    int32_t plagueE8;
    uint8_t reserved0ec[0x4];
    int32_t plagueState;
    uint8_t reserved0f4[0x8];
    int32_t plagueFc;
    uint8_t reserved100[0x8];
} GodEffectBuilding;
_Static_assert(sizeof(GodEffectBuilding) == 0x108 &&
    offsetof(GodEffectBuilding, state) == 0x0 &&
    offsetof(GodEffectBuilding, owner) == 0x1 &&
    offsetof(GodEffectBuilding, celebrantWalkerId) == 0x2a &&
    offsetof(GodEffectBuilding, numWorkers) == 0x40 &&
    offsetof(GodEffectBuilding, size) == 0x3 &&
    offsetof(GodEffectBuilding, houseSize) == 0x5 &&
    offsetof(GodEffectBuilding, x) == 0x6 &&
    offsetof(GodEffectBuilding, y) == 0x8 &&
    offsetof(GodEffectBuilding, gridOffset) == 0xc &&
    offsetof(GodEffectBuilding, type) == 0x10 &&
    offsetof(GodEffectBuilding, subtype) == 0x12 &&
    offsetof(GodEffectBuilding, loadsStored) == 0x14 &&
    offsetof(GodEffectBuilding, housePopulation) == 0x1c &&
    offsetof(GodEffectBuilding, frogWalkerId) == 0x2e &&
    offsetof(GodEffectBuilding, patrolCycle) == 0x34 &&
    offsetof(GodEffectBuilding, nextPart) == 0x3a &&
    offsetof(GodEffectBuilding, pyramidVariant) == 0x54 &&
    offsetof(GodEffectBuilding, pyramidWorkPhase) == 0x55 &&
    offsetof(GodEffectBuilding, houseIsSick) == 0x87 &&
    offsetof(GodEffectBuilding, storageSlot) == 0xc1 &&
    offsetof(GodEffectBuilding, plagueE8) == 0xe8 &&
    offsetof(GodEffectBuilding, plagueState) == 0xf0 &&
    offsetof(GodEffectBuilding, plagueFc) == 0xfc,
    "native PharaohGodEffectBuilding layout");

typedef struct GodEffectWalker {
    uint8_t reserved000[0xa];
    uint8_t type;
    uint8_t variant;
    uint8_t reserved00c[0x2];
    uint8_t state;
    uint8_t reserved00f[0x15];
    int16_t destinationX;
    int16_t destinationY;
    uint8_t reserved028[0xe];
    int16_t waitTicks;
    uint8_t actionState;
    uint8_t native39;
    uint8_t reserved03a[0xc];
    uint8_t noDestination;
    uint8_t reserved047[0x1];
    uint8_t native48;
    uint8_t native49;
    uint8_t reserved04a[0x10];
    int16_t homeBuilding;
    int16_t targetBuilding;
    int16_t pyramidPart;
    uint8_t reserved060[0x4];
    uint8_t native64;
    uint8_t reserved065[0xb];
    int16_t sequence;
    uint8_t native72;
    uint8_t reserved073[0x25];
    int32_t graphicGroup;
    uint8_t reserved09c[0xe8];
} GodEffectWalker;
_Static_assert(sizeof(GodEffectWalker) == 0x184 &&
    offsetof(GodEffectWalker, type) == 0xa &&
    offsetof(GodEffectWalker, variant) == 0xb &&
    offsetof(GodEffectWalker, pyramidPart) == 0x5e &&
    offsetof(GodEffectWalker, sequence) == 0x70 &&
    offsetof(GodEffectWalker, graphicGroup) == 0x98 &&
    offsetof(GodEffectWalker, state) == 0xe &&
    offsetof(GodEffectWalker, destinationX) == 0x24 &&
    offsetof(GodEffectWalker, destinationY) == 0x26 &&
    offsetof(GodEffectWalker, waitTicks) == 0x36 &&
    offsetof(GodEffectWalker, actionState) == 0x38 &&
    offsetof(GodEffectWalker, native39) == 0x39 &&
    offsetof(GodEffectWalker, noDestination) == 0x46 &&
    offsetof(GodEffectWalker, native48) == 0x48 &&
    offsetof(GodEffectWalker, native49) == 0x49 &&
    offsetof(GodEffectWalker, homeBuilding) == 0x5a &&
    offsetof(GodEffectWalker, targetBuilding) == 0x5c &&
    offsetof(GodEffectWalker, native64) == 0x64 &&
    offsetof(GodEffectWalker, native72) == 0x72,
    "native PharaohGodEffectWalker layout");

/* Player record 0x00EA1870 + player * 0x49D8. */
typedef struct GodEffectCity {
    uint8_t reserved000[0x42d8];
    int32_t kingdom;                          /* 0x004E96C0 target */
    uint8_t reserved42dc[0xb0];
    int32_t godStatusChanged;
    uint8_t reserved4390[0xa];
    int8_t godMood[5];
    uint8_t reserved439f[0x5];
    int8_t godWrath[5];
    uint8_t reserved43a9[0x37];
    int32_t monthsSinceFestival[5];
    uint8_t reserved43f4[0x104];
    int32_t festivalSize;
    int32_t festivalMonthsLeft;
    int32_t festivalGod;
    uint8_t reserved4504[0x24];
    int32_t festivalWaitA, festivalWaitB; /* 0x4528/0x452C */
    uint8_t reserved4530[0x9c];
    int32_t effect45cc, effect45d0;
    uint8_t reserved45d4[0x1e0];
    int32_t effect47b4;
    uint8_t reserved47b8[0x5e];
    int8_t godBlessing[5];
    uint8_t reserved481b[0x45];
    int32_t storageSpace[36];
    int32_t storageStored[36];
    int32_t plagueWalkers;
    int16_t effect4984, effect4986, effect4988;
    uint8_t reserved498a[0x2];
    int32_t effect498c;
    uint8_t reserved4990[0x4];
    int32_t effect4994, effect4998;
    uint8_t reserved499c[0x3c];
} GodEffectCity;
_Static_assert(sizeof(GodEffectCity) == 0x49d8 &&
    offsetof(GodEffectCity, kingdom) == 0x42d8 &&
    offsetof(GodEffectCity, godStatusChanged) == 0x438c &&
    offsetof(GodEffectCity, godMood) == 0x439a &&
    offsetof(GodEffectCity, godWrath) == 0x43a4 &&
    offsetof(GodEffectCity, monthsSinceFestival) == 0x43e0 &&
    offsetof(GodEffectCity, festivalSize) == 0x44f8 &&
    offsetof(GodEffectCity, festivalMonthsLeft) == 0x44fc &&
    offsetof(GodEffectCity, festivalGod) == 0x4500 &&
    offsetof(GodEffectCity, festivalWaitA) == 0x4528 &&
    offsetof(GodEffectCity, festivalWaitB) == 0x452c &&
    offsetof(GodEffectCity, effect45cc) == 0x45cc &&
    offsetof(GodEffectCity, effect45d0) == 0x45d0 &&
    offsetof(GodEffectCity, effect47b4) == 0x47b4 &&
    offsetof(GodEffectCity, godBlessing) == 0x4816 &&
    offsetof(GodEffectCity, effect4984) == 0x4984 &&
    offsetof(GodEffectCity, effect4986) == 0x4986 &&
    offsetof(GodEffectCity, effect4988) == 0x4988 &&
    offsetof(GodEffectCity, effect498c) == 0x498c &&
    offsetof(GodEffectCity, effect4994) == 0x4994 &&
    offsetof(GodEffectCity, effect4998) == 0x4998 &&
    offsetof(GodEffectCity, storageSpace) == 0x4860 &&
    offsetof(GodEffectCity, storageStored) == 0x48f0 &&
    offsetof(GodEffectCity, plagueWalkers) == 0x4980,
    "native PharaohGodEffectCity layout");

typedef struct GodFormation {
    uint8_t inUse;
    uint8_t reserved001[0x5];
    int16_t buildingId;
    int16_t walkers[16];
    uint8_t reserved028[0x1a];
    uint8_t hasFort;
    uint8_t reserved043[0x37];
    int16_t strength;
    uint8_t reserved07c[0x14];
} GodFormation;
_Static_assert(sizeof(GodFormation) == 0x90 &&
    offsetof(GodFormation, inUse) == 0x0 &&
    offsetof(GodFormation, buildingId) == 0x6 &&
    offsetof(GodFormation, walkers) == 0x8 &&
    offsetof(GodFormation, hasFort) == 0x42 &&
    offsetof(GodFormation, strength) == 0x7a,
    "native PharaohGodFormation layout");

typedef struct GodEffectContext {
    GodEffectBuilding *buildings; /* 0x007999D8 */
    const int32_t *highestBuildingId; /* 0x0078D790 */
    /* The same storage as walkerCreate->walkers. */
    GodEffectWalker *walkers; /* 0x00BCD5F8 */
    GodEffectCity *cities;
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    /* The census change of native 0x004E90F0. */
    MigrationContext *migration;
    const TutorialCompletionContext *tutorial;
    WalkerCreateContext *walkerCreate;
    const RandomGeneratorContext *random;
    const RoadAccessMap *roadMap;
    const MapRingActorSearchContext *ringSearch;
    const int32_t *mapWidth; /* 0x00BCA2D0 */
    const int32_t *mapHeight; /* 0x00BCA2D4 */
    void (*debugOutput)(void *userData, const char *text); /* OutputDebugStringA */
    void *debugUserData;
    /* Pyramid queries. */
    const uint8_t *pyramidScenario; /* 0x00E38EC3 */
    PyramidSummaryContext *pyramidSummary;
    uint32_t pyramidStyle;
    const int32_t *regularPartCounts;
    const int32_t *styleFivePartCounts;
    int32_t *frontierParts;
    int32_t *frontierCount; /* 0x00EAAF58 */
    const int32_t *complexTempleByVariant;
    const int32_t *variantEntryOffsets; /* 0x005F5D08 */
    const int32_t *gridStart; /* 0x00BCA2D8 */
    MapSurfaceContext *surface;
    const int32_t *segmentBlocked; /* 0x00EAAE90 */
    /* Curses and plagues (the native 0x004C47A0 subtree). The lifecycle
       owns destroy-by-fire, sound, routing and the message flag. */
    LifecycleContext *lifecycle;
    GodFormation *formations; /* 0x00BCB9C8 */
    CrtRandom *crtRandom; /* 0x00604950 */
    const int32_t *buildingCountTotal; /* 0x00705AF0 */
    const int32_t *industryActiveCount; /* 0x0078D64C */
    const CityUndoStorageContext *storageDeliver;
    /* Stride 0xC4; the WORD capacity is at +0x2C + 2 * resource. */
    const uint8_t *storageSlots; /* 0x007900C0 */
    DigitalSoundDeviceState *soundDevice;
    const DigitalSoundStreamCloseOperations *soundStreamOperations;
    int32_t *ambientOverride; /* 0x00F55B94 */
    int32_t *hailTicks; /* 0x0078D7A0 */
    int32_t *frogPlagueScratch; /* 0x0078D7A8 */
    uint8_t *noncitizenRouting;
    const int32_t *mapOrigin;
    int32_t *plagueHouse; /* 0x0070E12C */
    int32_t *plagueActive; /* 0x0070E138 */
    uint32_t *tileImages;
    const uint32_t *pileImageFirst; /* 0x00F566BC */
    const uint32_t *extendedPileImageFirst; /* 0x00F57204 */
    const uint32_t *emptyPileImage; /* 0x00F566B4 */
    /* Dispatcher 0x004C47A0 and festivals 0x004EA000/0x00461950/0x00461B20.
       The messages are those of the native publisher 0x004E0CF0. */
    const CityMessagePublishContext *messages;
    uint32_t *event54Popup; /* 0x00E950DC */
    const int16_t *godsEnabled; /* 0x007848E2, 5 WORDs */
    /* 0x00D38360 + 0x1C, the target of native 0x004BD5E0. */
    int32_t *floodQuality; /* 0x00D3837C */
    int32_t *locustCountdown; /* 0x0078D79C */
    /* The states of native 0x004C3AC0, 0x004C42B0, 0x004B5420 and
       0x00480180 (resultX/resultY). */
    WorkshopInputState *workshopState;
    BastBlessingState *bast;
    WalkerTileChainContext *tileChain;
    RoadAccessContext *roadAccess;
    const int32_t *activeBuildingCounts; /* 0x0070573C, by type */
    const int32_t *celebrantPercent; /* 0x005DA544, 4 DWORDs */
    const int32_t (*celebrantTypes)[12]; /* 0x005DA554, 4 zero-terminated lists */
    int32_t *celebrantCounters; /* 0x00D0569C..0x00D056E0 DWORDs */
    uint8_t *pyramidHurryFlag; /* 0x00EAAF5C, a byte */
    int32_t *pyramidHurryParts; /* 0x0078D7A4 */
} GodEffectContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void HousePlagueClear(GodEffectContext *c, int32_t buildingId);          /* 0x0042FB30 */
uint8_t HousePlagueSpawn(GodEffectContext *c, int32_t buildingId);       /* 0x0042FE90, AL */
void WalkerPatrolSetTarget(GodEffectContext *c, int32_t walkerId);      /* 0x004B1DF0 */
void FrogTrySpawn(GodEffectContext *c, int32_t buildingId);              /* 0x004E7300 */
void FrogSpawn(GodEffectContext *c, int32_t buildingId, int32_t x, int32_t y); /* 0x004E7410 */
int32_t FrogFindWater(GodEffectContext *c, int32_t buildingId,
    int32_t *x, int32_t *y);                                                               /* 0x004E75A0 */
int32_t PyramidProgressBand(GodEffectContext *c);                          /* 0x004F5340 */
uint8_t PyramidReadyForCompletion(GodEffectContext *c, int32_t buildingId); /* 0x004F53D0, AL */
/* The native result is the byte in AL: 1 when the plague started. */
uint8_t CityStartPlague(GodEffectContext *c, uint8_t force);               /* 0x0042FCF0 */
int32_t SethStorageCurse(GodEffectContext *c);                             /* 0x004C3950 */
uint32_t SethDestroyStrongestFort(GodEffectContext *c);                   /* 0x004C41B0 */
void DestroyBestHouses(GodEffectContext *c);                               /* 0x004C45E0 */
void Hailstorm(GodEffectContext *c);                                         /* 0x004E6ED0 */
void FrogPlague(GodEffectContext *c, int32_t strength);                     /* 0x004E70B0 */
uint32_t PtahMajorCurse(GodEffectContext *c);                              /* 0x004C3ED0 */
void PtahMinorCurse(GodEffectContext *c, int32_t destroy);                 /* 0x004C4020 */
void StorageRemoveLoads(GodEffectContext *c, int32_t buildingId, int32_t loads); /* 0x0045B700 */
void UniqueBuildingSpawnCelebrants(GodEffectContext *c, int32_t total);         /* 0x00461950 */
void UniqueBuildingSpawnCelebrant(GodEffectContext *c, int32_t buildingId);    /* 0x00461B20 */
void MonumentHurryWork(GodEffectContext *c, int32_t months);               /* 0x004F3AA0 */
void ReligionManagerFestivalMonthlyUpdate(GodEffectContext *c);                               /* 0x004EA000 */
void ReligionManagerCheckBlessingWrathTrigger(GodEffectContext *c, int32_t god, int32_t forced);     /* 0x004C47A0 */
