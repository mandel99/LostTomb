#pragma once

#include "events/EventQueries.h"
#include "city/Labor.h"
#include "building/OccupancyQuery.h"
#include "commerce/StorageQueries.h"

/* The part of the player record the walker phrases read. */
typedef struct WalkerPhrasePlayer {
    int32_t treasury,happiness;
    uint8_t reserved[4];
    int32_t healthRating;
    uint8_t reserved2[8];
    uint32_t population;
    uint8_t reserved3[0x27fe];
    uint16_t tradeState[36];
    int16_t tradeKeep[36],resourcePermissions[36];
    uint8_t reserved4[0x21a];
    int32_t foodMonths;
    uint8_t reserved5[0x10];
    LaborCategory labor[10];
    uint8_t reserved6[4];
    uint32_t freeWorkers;
    int32_t unemploymentRate;
    uint8_t reserved7[4];
    int32_t unfilledJobs;
    uint8_t reserved8[0x18];
    uint32_t taxCollectedHouses,taxCollectedPeople,taxUncollectedHouses,taxUncollectedPeople;
    uint8_t reserved9[0x1694];
    uint32_t caravanImportResource;
    uint8_t reserved10[0x10];
    int32_t kingdomRating;
    uint8_t reserved11[0xa8];
    int32_t averageEntertainment;
    uint8_t reserved12[0x12];
    int8_t godDisplayedMoods[5];
    uint8_t reserved13[0x1a1];
    uint32_t sentimentLowMoodCause;
    uint8_t reserved14[0xf0];
    uint32_t enemyPresenceTicks;
    uint8_t reserved15[0x30];
    uint8_t militaryCount;
    uint8_t reserved16[0x1b7];
    uint32_t reservedWaitFlag;
    uint8_t reserved17[0xcc];
    int32_t resourceStock[36];
    uint8_t reserved18[4];
    int16_t raTradeBonusMonths,raTradePenaltyMonths,raTradeMinorPenaltyMonths;
    uint8_t reserved19[0x16];
    uint32_t boatsOut;
    uint8_t reserved20[0x40];
} WalkerPhrasePlayer;

/* Actual77DE00 external-trader records and77AF00 resource-table overlay. */
typedef struct WalkerPhraseTrader {
    uint8_t reserved[4],route,reserved2;
    uint8_t exports[36],imports[36],reserved3[28];
} WalkerPhraseTrader;
typedef struct WalkerPhraseResource {
    uint32_t firstTraderId,secondTraderId;
    uint8_t reserved[80];
} WalkerPhraseResource;

typedef enum WalkerPhraseStatus {
    WalkerPhraseValue,
    WalkerPhraseDivideByZero,
    WalkerPhraseDivideOverflow
} WalkerPhraseStatus;
typedef struct WalkerPhraseResult {
    WalkerPhraseStatus status;
    uint32_t value;
} WalkerPhraseResult;

typedef struct WalkerPhraseContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8, 388-byte saved walkers */
    BuildingTypeRecord *buildings; /* 0x007999D8, 264-byte buildings */
    volatile WalkerPhrasePlayer *players; /* 0x00EA187C, 0x49D8-byte profiles */
    const volatile uint32_t *currentPlayer; /* 0x00EAAC28 */
    const BuildingModelRecord *models; /* 0x00705EA4, 40-byte rows */
    const BuildingStorageRecord *storages; /* 0x007900B8, 196-byte rows */
    const WalkerPhraseTrader *traders; /* 0x0077DE00, 106-byte rows */
    const WalkerPhraseResource *resources; /* 0x0077AF00, 88-byte rows */
    const int32_t *routeLimits,*routeTraded,*exportKeep; /* 0x0077646C, 0x0077592C, 0x00775810 */
    ScenarioEvent *events; /* 0x00785D74, 124-byte records */
    const volatile int32_t *eventCount; /* 0x00785D70 */
    uint8_t *invasionSearchFlag; /* 0x0078A634 */
    int32_t *currentEventIndex; /* 0x005D9A40 */
    const EventCalendarView *calendar;
    OccupancyState *occupancy; /* actual grids/objects; buildings view unused */
    const volatile uint32_t *processingMode; /* 0x00D386D4 */
    const volatile uint32_t *legionCount,*randomSecond7; /* 0x00BCB9B4, 0x00D3B374 */
    const volatile int32_t *floodQuality;
    const volatile uint8_t *hasFloodplain;
    volatile uint8_t *weights; /* 0x00F55BA4, 8 bytes */
    volatile uint32_t *sharedResult,*distanceX,*distanceY; /* 0x00EADCDC, 0x00D3B4FC, 0x00D3B4F8 */
} WalkerPhraseContext;

/* Complete53D3A0: fullDWORD total is consumed directly by53C060's IDIV.
 * allDefaults is the caller's actual BYTE; only the native clear paths write
 * it. Both output-pointer aliases and the two initial DWORD stores survive. */
WalkerPhraseResult WalkerPhraseBuildWeights(
    const WalkerPhraseContext *,volatile uint8_t weights[8],
    volatile uint8_t *allDefaults);
WalkerPhraseResult WalkerPhraseChooseCategory(
    const WalkerPhraseContext *); /*53C060,fullEAX0..9*/

/* The observed4BF9D0 consumer tests AL; unused upper-register residues are not
 * C inputs or outputs. Occupancy uses actual building X/Y and the existing
 * real region algorithm, avoiding a copied compact XY building pool. */
uint8_t WalkerPhraseProcessingBlocked(const WalkerPhraseContext *);
uint32_t WalkerPhraseTradeCanExport(const WalkerPhraseContext *,
    uint32_t player,int32_t trader,int32_t resource); /*4434E0*/
uint32_t WalkerPhraseTradeCanImport(const WalkerPhraseContext *,
    uint32_t player,int32_t trader,int32_t resource); /*4435F0*/
uint32_t WalkerPhraseStorageCanExport(const WalkerPhraseContext *,
    int32_t walker,uint32_t player,int32_t building,int32_t trader); /*45CF50*/
uint32_t WalkerPhraseStorageCanImport(const WalkerPhraseContext *,
    int32_t walker,uint32_t player,int32_t building,int32_t trader); /*45D180*/

/* Complete53C100 effects. The real4F7E50 caller ignores EAX, so normal return
 * exposes no incidental register value, including the nonpositive-ID arm.
 * Non-VALUE status is the real native IDIV#DE; host must raise immediately.
 * No whole pool copy, general native-memory emulation or endpoint callbacks. */
WalkerPhraseStatus WalkerPhraseUpdate(
    const WalkerPhraseContext *,int32_t walkerId);
