#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
    EmpireObjectSize = 98,
    EmpireRouteSize = 324,
    EmpireCityResourceSlots = 8,
    EmpireCitySoldResourceSlots = 14,
    EmpireObjectCount = 200,
    EmpireCityCount = 61,
    EmpireResourceCount = 36,
    EmpireRouteCount = 50,
    EmpireRoutePointCount = 50
};

/* EmpireObjectRecord.kind. The image refresh gives a city (1) its
   city image and an ornament (0) its own image offset; the map draw writes
   a label (2) as its name text and, in the editor only, an invasion
   point (3) as its path number, and skips kinds from 4 up. */
typedef enum EmpireObjectKind {
    EmpireObjectOrnament = 0,
    EmpireObjectCity = 1,
    EmpireObjectLabel = 2,
    EmpireObjectInvasionPoint = 3
} EmpireObjectKind;

/* The empire city type (EmpireObjectRecord.cityType, copied to the
   city record's kind). The empire editor names them in order "Our city",
   "Pharaoh Trade City", "Pharaoh City", "Egyptian Trade City",
   "Egyptian City", "Foreign Trade City" and "Foreign City"; the trade
   code accepts 1, 3 and 5, the editor keeps one city of type 0 (others
   become 4) and one of 1 or 2 (others become 3 or 4), and the food count
   skips types above 6. */
typedef enum EmpireCityType {
    EmpireCityOurs = 0,
    EmpireCityPharaohTrade = 1,
    EmpireCityPharaoh = 2,
    EmpireCityEgyptianTrade = 3,
    EmpireCityEgyptian = 4,
    EmpireCityForeignTrade = 5,
    EmpireCityForeign = 6
} EmpireCityType;

/* EmpireRoute.kind: the map moves a ship sprite along a sea
   route (2) and a land sprite along any other. */
typedef enum EmpireRouteKind {
    EmpireRouteLand = 1,
    EmpireRouteSea = 2
} EmpireRouteKind;

typedef struct EmpireObjectRecord {
    uint8_t kind;
    uint8_t inUse;
    uint8_t animationFrame;
    uint8_t reserved;
    int16_t x;
    int16_t y;
    int16_t imageWidth;
    int16_t imageHeight;
    uint16_t imageId;
    uint16_t imageOffset;
    uint8_t reserved2[3];
    /* Text 86 Left/Top/Right/Bottom: the editor button 0x004083F0 cycles it
       0..3 (0x00408411-0x0040842A); 0052EC50 shows it (0x0052F295). */
    uint8_t textAlign;
    int16_t secondaryX; /* moved instead of x/y while the editor edits the second position */
    int16_t secondaryY;
    uint8_t cityType;
    uint8_t nameId;
    uint8_t routeId;
    uint8_t isOpen;
    int16_t costToOpen;
    uint8_t soldResources[EmpireCitySoldResourceSlots];
    uint8_t reserved3[7];
    uint8_t cityTypeCountdown;
    uint8_t boughtResources[EmpireCityResourceSlots];
    uint8_t invasionPathId;
    uint8_t invasionYears;
    uint8_t tradeAmounts[36];
} EmpireObjectRecord;

typedef struct EmpireCityRecord {
    uint8_t inUse;
    uint8_t reserved;
    uint8_t kind;
    uint8_t nameId;
    uint8_t routeId;
    uint8_t isOpen;
    uint8_t buys[EmpireResourceCount];
    uint8_t sells[EmpireResourceCount];
    int16_t costToOpen;
    int16_t unreadDefault;
    int16_t traderEntryDelay;
    int16_t traderBlocked;
    int16_t mapObject;
    uint8_t isSeaTrade;
    uint8_t reserved2;
    int16_t traderWalkers[8];
} EmpireCityRecord;

typedef struct EmpireTradeAmounts {
    int32_t resource[EmpireResourceCount];
} EmpireTradeAmounts;

typedef struct EmpireRoutePoint {
    int16_t x;
    int16_t y;
    uint8_t segment; /* of a path sample: the route point it follows */
    uint8_t reserved;
} EmpireRoutePoint;

/* One trade or army route of the native array 0x00776FB0. */
typedef struct EmpireRoute {
    uint8_t step;             /* pixels between two path samples */
    uint8_t reserved[3];
    EmpireRoutePoint *path;   /* heap samples along the points */
    EmpireRoutePoint points[EmpireRoutePointCount];
    int32_t pathLength;
    int32_t pathCapacity;
    int16_t firstObject;
    int16_t lastObject;
    uint8_t kind;
    uint8_t pointCount;
    uint8_t inUse;
    uint8_t reserved2;
} EmpireRoute;

typedef struct EmpireScrollBounds {
    int32_t x;
    int32_t y;
    int32_t contentWidth;
    int32_t contentHeight;
    int32_t horizontalInset;
    int32_t topInset;
    int32_t bottomInset;
    int32_t windowWidth;
    int32_t windowHeight;
} EmpireScrollBounds;

typedef struct EmpireCityImageCatalog {
    int32_t defaultCityGroup;      /* 0x00F56444 */
    int32_t rankTenCityGroup;     /* 0x00F56954 */
    int32_t typeTwoCityGroup;     /* 0x00F5693C */
    int32_t typeFourCityGroup;    /* 0x00F56964 */
    const int32_t (*nameOffsets)[2]; /* 0x005D2A38 */
} EmpireCityImageCatalog;

bool EmpireCityHasTradeLimit(
    const EmpireCityRecord *cities,
    const EmpireTradeAmounts *routeLimits,
    int32_t cityId, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty);
uint32_t EmpireCanImportResource(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty);
uint32_t EmpireCanImportResourcePotentially(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty);
uint32_t EmpireCanExportResourcePotentially(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty);
uint32_t EmpireCanExportResource(
    const EmpireCityRecord cities[EmpireCityCount],
    const EmpireTradeAmounts *routeLimits, int32_t resourceKind,
    int16_t raBonus, int16_t raPenalty, int16_t raMinorPenalty);

/* Complete typed translations of native 0x00443040, 0x00444950 and
   0x00444A00. Native callers guarantee valid record and resource indices. */
uint32_t EmpireObjectCityBuysResource(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    uint32_t resourceKind);
uint32_t EmpireObjectCitySellsResource(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    uint32_t resourceKind);
uint32_t EmpireTradeCitySellsResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind);
uint32_t EmpireAnyCitySellsResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind);
int32_t EmpireObjectCityImage(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    int32_t scenarioRank,
    const EmpireCityImageCatalog *catalog);
uint32_t EmpireOurCitySellsResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind);
uint32_t EmpireAnyCityBuysResource(
    const EmpireObjectRecord *objects, uint32_t resourceKind);
void EmpireCityResetYearlyTradeAmounts(
    const EmpireCityRecord *cities,
    EmpireTradeAmounts *tradeAmounts);
/* 0x00444920: the empire city (0x0077DE00, 61 records of 0x6A bytes) whose
   map object (+0x56) is `object`; 0 when none is in use with it. */
int32_t WorldMapGetCityForObject(const EmpireCityRecord *cities, int32_t object);
bool EmpireCityIsTradeRouteOpen(
    const EmpireCityRecord *cities, uint32_t routeId);
int32_t EmpireCityForTradeRoute(
    const EmpireCityRecord *cities, uint32_t routeId);
void EmpireEditorObjectsStart(
    EmpireObjectRecord objects[EmpireObjectCount],
    int16_t *selectedScenarioFlag);
void EmpireEditorUpdateCityKinds(
    EmpireObjectRecord objects[EmpireObjectCount]);
int32_t EmpireCountFoodKinds(
    const EmpireObjectRecord *objects);
bool EmpireEditorFoodKindsValid(
    const EmpireObjectRecord *objects);
int32_t EmpireRouteFindForCity(
    const EmpireObjectRecord *objects,
    const EmpireCityRecord *cities,
    EmpireRoute *routes, int32_t cityId,
    uint8_t *oursFirst);
uint32_t EmpireRouteIsSea(
    const EmpireRoute *routes, int32_t routeKind);
int32_t EmpireRouteTravelMonths(
    const EmpireRoute *route);
uint8_t EmpireObjectTradeAmount(
    const EmpireObjectRecord *objects, int32_t objectIndex,
    int32_t resourceKind);
void EmpireCheckScrollBoundaries(
    EmpireScrollBounds *bounds);

/* Actual442800 scalar view. Each pointer borrows its Native DWORD cell;
 * x/y stores publish immediately, rather than through a copied bounds owner.
 * Fields have their actual distinct Native storage and remain game-thread
 * stable between the original loads. Native arithmetic wraps32 bits before
 * each signed comparison. */
typedef struct EmpireScrollBorrowedBounds {
    int32_t *x,*y;                     /* 0x00775910 0x0077590C */
    const int32_t *contentWidth,*contentHeight; /* 0x005D2A10 0x005D2A14 */
    const int32_t *horizontalInset;    /* 0x005D2A18 */
    const int32_t *topInset,*bottomInset; /* 0x005D2A1C 0x005D2A20 */
    const int32_t *windowWidth,*windowHeight; /* 0x00E38D9C 0x00E38D98 */
} EmpireScrollBorrowedBounds;

void EmpireCheckScrollBoundariesBorrowed(
    const EmpireScrollBorrowedBounds *);
/* Pharaoh.exe 0x00442730: moves the native map origin 20 pixels. */
void EmpireScrollMap(
    const EmpireScrollBorrowedBounds *bounds, int32_t direction);
