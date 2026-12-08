#ifndef PHARAOH_TRADER_LIVE_H
#define PHARAOH_TRADER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Land trade caravan (Pharaoh.exe 0x00491420, type 19) and native trader
   (0x0049A150, type 58). Both trade with storage yards picked by the trader
   yard search; the caravan uses its empire trader record, the native trader
   trader 0. Yard searches leave their road tile in result_x/result_y. */
typedef struct PharaohTraderWalkerLive {
    void *user_data;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpse_tick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detach_slot)(void *, int32_t);                                  /* 0x004B3250 */
    uint8_t (*queued_for_ferry)(void *, int32_t);                          /* 0x004A35E0 */
    int32_t (*yard_search)(void *, int32_t walker, int32_t x, int32_t y,
        int32_t trader, int32_t region);                                   /* 0x004450C0 */
    uint32_t (*storage_can_export)(void *, int32_t walker, uint32_t owner,
        int32_t building, int32_t trader);                                 /* 0x0045CF50 */
    uint32_t (*storage_can_import)(void *, int32_t walker, uint32_t owner,
        int32_t building, int32_t trader);                                 /* 0x0045D180 */
    int32_t (*trade_export)(void *, int32_t player, int32_t building, int32_t trader); /* 0x0045D010 */
    int32_t (*trade_import)(void *, int32_t player, int32_t building, int32_t trader); /* 0x0045D370 */
    void (*record_bought)(void *, int32_t walker, int32_t resource);       /* 0x00444BD0 */
    void (*record_sold)(void *, int32_t walker, int32_t resource);         /* 0x00444B80 */
    const int32_t *current_walker;     /* 0x00D056F8 */
    const int32_t *result_x;           /* 0x00D3B4E4, low WORD read */
    const int32_t *result_y;           /* 0x00D3B4E0, low WORD read */
    const uint8_t *players;            /* 0x00EA1870, stride 0x49D8, exit tile +0x2780 */
    const uint32_t *current_player;    /* 0x00EAAC28 */
    const uint8_t *traders;            /* 0x0077DE00, 106-byte rows, route +4 */
    int32_t *route_traded;             /* 0x0077592C, 36 DWORDs per route */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *image_direction;          /* 0x00E94E00 */
    const int32_t (*image_groups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets;     /* 0x005D048C */
    const int8_t (*cart_offsets)[2];   /* 0x005DC23C, 8 pairs */
    const int32_t *walker_type_stats;  /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
} PharaohTraderWalkerLive;

/* Trade ship (Pharaoh.exe 0x00491A90, type 20). Dock and water searches
   leave their tile in result_x/result_y. */
typedef struct PharaohTradeShipLive {
    void *user_data;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpse_tick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detach_slot)(void *, int32_t);                                  /* 0x004B3250 */
    void (*water_next_to)(void *, int32_t x, int32_t y, int32_t size);     /* 0x004806C0 */
    int32_t (*claim_dock)(void *, int32_t walker);                         /* 0x004808A0 */
    int32_t (*waiting_position)(void *, int32_t walker);                   /* 0x004809B0 */
    int32_t (*dock_index)(void *, int32_t building);                       /* 0x00480860 */
    uint32_t (*assignment_invalid)(void *, int32_t walker);                /* 0x00495AF0 */
    int32_t (*can_leave_dock)(void *, int32_t walker);                     /* 0x00495A40 */
    void (*post_message)(void *, int32_t message);                         /* 0x004E0CF0 */
    int32_t (*sweep_passed)(void *, int32_t x, int32_t y);                 /* 0x0047A1C0, AL */
    const int32_t *current_walker;     /* 0x00D056F8 */
    const int32_t *result_x;           /* 0x00D3B4E4 */
    const int32_t *result_y;           /* 0x00D3B4E0 */
    const int16_t *walker_heads;       /* 0x00B350DC */
    const uint8_t *river_exit_x;       /* 0x00784C90, low BYTE read */
    const uint8_t *river_exit_y;       /* 0x00784C92, low BYTE read */
    uint32_t *event_popup;             /* 0x00E950DC */
    int32_t *blocked_messages;         /* 0x00E95184 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *image_direction;          /* 0x00E94E00 */
    const int32_t (*image_groups)[2];  /* 0x00F55BB4, stride 8 */
    const int32_t *walker_type_stats;  /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
} PharaohTradeShipLive;

void pharaoh_walker_trade_ship_action_live(const PharaohTradeShipLive *c); /* 0x00491A90 */
/* Dock pusher (Pharaoh.exe 0x00494F70, type 38): carries goods between a
   docked trade ship and storage yards. */
typedef struct PharaohDockPusherLive {
    void *user_data;
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpse_tick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detach_slot)(void *, int32_t);                                  /* 0x004B3250 */
    uint8_t (*queued_for_ferry)(void *, int32_t);                          /* 0x004A35E0 */
    void (*cart_image)(void *, int32_t);                                   /* 0x0048B4A0 */
    int32_t (*import_destination)(void *, int32_t dock);                   /* 0x00495840 */
    int32_t (*export_destination)(void *, int32_t dock);                   /* 0x00495950 */
    int32_t (*buy_into_yard)(void *, int32_t yard, int32_t resource, int32_t city,
        int32_t ship);                                                     /* 0x00445980 */
    int32_t (*sell_from_yard)(void *, int32_t yard, int32_t resource, int32_t city,
        int32_t ship);                                                     /* 0x00445E50 */
    const int32_t *current_walker;     /* 0x00D056F8 */
    const uint32_t *terrain;           /* 0x00AF598C */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *image_direction;          /* 0x00E94E00 */
    const int32_t (*image_groups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets;     /* 0x005D048C */
    const int8_t (*cart_offsets)[2];   /* 0x005DC23C, 8 pairs */
    const int32_t *walker_type_stats;  /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
} PharaohDockPusherLive;

void pharaoh_walker_dock_pusher_action_live(const PharaohDockPusherLive *c); /* 0x00494F70 */
void pharaoh_walker_trade_caravan_action_live(const PharaohTraderWalkerLive *c); /* 0x00491420 */
void pharaoh_walker_native_trader_action_live(const PharaohTraderWalkerLive *c); /* 0x0049A150 */
#endif
