#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"

/* Land trade caravan (Pharaoh.exe 0x00491420, type 19) and native trader
   (0x0049A150, type 58). Both trade with storage yards picked by the trader
   yard search; the caravan uses its empire trader record, the native trader
   trader 0. Yard searches leave their road tile in resultX/resultY. */
typedef struct TraderWalkerLive {
    void *userData;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpseTick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detachSlot)(void *, int32_t);                                  /* 0x004B3250 */
    uint8_t (*queuedForFerry)(void *, int32_t);                          /* 0x004A35E0 */
    int32_t (*yardSearch)(void *, int32_t walker, int32_t x, int32_t y,
        int32_t trader, int32_t region);                                   /* 0x004450C0 */
    uint32_t (*storageCanExport)(void *, int32_t walker, uint32_t owner,
        int32_t building, int32_t trader);                                 /* 0x0045CF50 */
    uint32_t (*storageCanImport)(void *, int32_t walker, uint32_t owner,
        int32_t building, int32_t trader);                                 /* 0x0045D180 */
    int32_t (*tradeExport)(void *, int32_t player, int32_t building, int32_t trader); /* 0x0045D010 */
    int32_t (*tradeImport)(void *, int32_t player, int32_t building, int32_t trader); /* 0x0045D370 */
    void (*recordBought)(void *, int32_t walker, int32_t resource);       /* 0x00444BD0 */
    void (*recordSold)(void *, int32_t walker, int32_t resource);         /* 0x00444B80 */
    const int32_t *currentWalker;     /* 0x00D056F8 */
    const int32_t *resultX;           /* 0x00D3B4E4, low WORD read */
    const int32_t *resultY;           /* 0x00D3B4E0, low WORD read */
    const CityRecord *players;            /* 0x00EA1870 */
    const uint32_t *currentPlayer;    /* 0x00EAAC28 */
    const uint8_t *traders;            /* 0x0077DE00, 106-byte rows, route +4 */
    int32_t *routeTraded;             /* 0x0077592C, 36 DWORDs per route */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *imageDirection;          /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets;     /* 0x005D048C */
    const int8_t (*cartOffsets)[2];   /* 0x005DC23C, 8 pairs */
    const int32_t *walkerTypeStats;  /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
} TraderWalkerLive;

/* Trade ship (Pharaoh.exe 0x00491A90, type 20). Dock and water searches
   leave their tile in resultX/resultY. */
typedef struct TradeShipLive {
    void *userData;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpseTick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detachSlot)(void *, int32_t);                                  /* 0x004B3250 */
    void (*waterNextTo)(void *, int32_t x, int32_t y, int32_t size);     /* 0x004806C0 */
    int32_t (*claimDock)(void *, int32_t walker);                         /* 0x004808A0 */
    int32_t (*waitingPosition)(void *, int32_t walker);                   /* 0x004809B0 */
    int32_t (*dockIndex)(void *, int32_t building);                       /* 0x00480860 */
    uint32_t (*assignmentInvalid)(void *, int32_t walker);                /* 0x00495AF0 */
    int32_t (*canLeaveDock)(void *, int32_t walker);                     /* 0x00495A40 */
    void (*postMessage)(void *, int32_t message);                         /* 0x004E0CF0 */
    int32_t (*sweepPassed)(void *, int32_t x, int32_t y);                 /* 0x0047A1C0, AL */
    const int32_t *currentWalker;     /* 0x00D056F8 */
    const int32_t *resultX;           /* 0x00D3B4E4 */
    const int32_t *resultY;           /* 0x00D3B4E0 */
    const int16_t *walkerHeads;       /* 0x00B350DC */
    const uint8_t *riverExitX;       /* 0x00784C90, low BYTE read */
    const uint8_t *riverExitY;       /* 0x00784C92, low BYTE read */
    uint32_t *eventPopup;             /* 0x00E950DC */
    int32_t *blockedMessages;         /* 0x00E95184 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *imageDirection;          /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];  /* 0x00F55BB4, stride 8 */
    const int32_t *walkerTypeStats;  /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
} TradeShipLive;

void WalkerTradeShipActionLive(const TradeShipLive *c); /* 0x00491A90 */
/* Dock pusher (Pharaoh.exe 0x00494F70, type 38): carries goods between a
   docked trade ship and storage yards. */
typedef struct DockPusherLive {
    void *userData;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpseTick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detachSlot)(void *, int32_t);                                  /* 0x004B3250 */
    uint8_t (*queuedForFerry)(void *, int32_t);                          /* 0x004A35E0 */
    void (*cartImage)(void *, int32_t);                                   /* 0x0048B4A0 */
    int32_t (*importDestination)(void *, int32_t dock);                   /* 0x00495840 */
    int32_t (*exportDestination)(void *, int32_t dock);                   /* 0x00495950 */
    int32_t (*buyIntoYard)(void *, int32_t yard, int32_t resource, int32_t city,
        int32_t ship);                                                     /* 0x00445980 */
    int32_t (*sellFromYard)(void *, int32_t yard, int32_t resource, int32_t city,
        int32_t ship);                                                     /* 0x00445E50 */
    const int32_t *currentWalker;     /* 0x00D056F8 */
    const uint32_t *terrain;           /* 0x00AF598C */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *imageDirection;          /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets;     /* 0x005D048C */
    const int8_t (*cartOffsets)[2];   /* 0x005DC23C, 8 pairs */
    const int32_t *walkerTypeStats;  /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
} DockPusherLive;

void WalkerDockPusherActionLive(const DockPusherLive *c); /* 0x00494F70 */
void WalkerTradeCaravanActionLive(const TraderWalkerLive *c); /* 0x00491420 */
void WalkerNativeTraderActionLive(const TraderWalkerLive *c); /* 0x0049A150 */
