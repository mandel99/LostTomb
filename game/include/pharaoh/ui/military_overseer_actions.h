#ifndef PHARAOH_UI_MILITARY_OVERSEER_ACTIONS_H
#define PHARAOH_UI_MILITARY_OVERSEER_ACTIONS_H

#include <stdint.h>

#include "pharaoh/military/legion_orders.h"
#include "pharaoh/walker/record_queries.h"

/* Buttons of the military overseer pages (window 7). Each company row of the
   table 0x005C4CD0 (advisor 2) has three buttons whose parameter is the
   company's ordinal 1..6: go to (0x0040A2F0), return to fort (0x0040A350) and
   kingdom service (0x0040A390). The navy rows of 0x005C4F00 (advisor 3) do the
   same for warships: 0x0040A560, 0x0040A5C0 and 0x0040A600. The footer button
   0x0040A450 (0x0040A550 on the navy page jumps to it) sends the units on
   kingdom service to the open military requests. */
enum {
    MILITARY_OVERSEER_RETURN_COMMAND = 0x0e, /* command of 0x004B6C20 */
    MILITARY_OVERSEER_KINGDOM_ADVISOR = 4,   /* advisor shown by 0x0040A0E0 */
    MILITARY_OVERSEER_REQUEST_ROWS = 5,
    /* Player record bytes that 0x0044D520 also tests before a troop request. */
    MILITARY_OVERSEER_PLAYER_LAND_READY = 0x4666,
    MILITARY_OVERSEER_PLAYER_SEA_READY = 0x4665,
    MILITARY_OVERSEER_PLAYER_SEA_READY_ALT = 0x4669,
    /* Popups opened through 0x004264D0 with the callback 0x0051F780. */
    MILITARY_OVERSEER_POPUP_REQUEST_NEEDS_SHIP = 0x24, /* company on land, only sea requests */
    MILITARY_OVERSEER_POPUP_REQUEST_NEEDS_LAND = 0x26, /* company on a ship, only land requests */
    MILITARY_OVERSEER_POPUP_NO_REQUEST = 0x28,
    MILITARY_OVERSEER_POPUP_CHOOSE_REQUEST = 0x66
};

typedef struct MilitaryOverseerActionContext {
    PharaohNativeLegionRecord *formations; /* 0x00BCB9C8, stride 0x90 */
    PharaohWalkerQueryRecord *walkers;     /* 0x00BCD5F8, stride 0x184 */
    int32_t *button_parameter;             /* 0x00D3B198 */
    const int32_t *map_grid_start;         /* 0x00BCA2D8 */
    uint8_t *current_window;               /* 0x00E38DDA */
    uint8_t *redraw_requested;             /* 0x00E38DCA */
    const uint8_t *player;                 /* 0x00EA1870 + 0x00EAAC28 * 0x49D8 */
    const uint8_t *dispatch_shown;         /* 0x005F8518 */
    int32_t *selected_request;             /* 0x006057E4 */
    void *user_data;
    int32_t (*nth_active_formation)(void *user_data, int32_t ordinal); /* 0x004B78B0 */
    void (*focus_tile)(void *user_data, int32_t tile);                  /* 0x00430CD0 */
    void (*legion_command)(void *user_data, int32_t formation,
        int32_t command);                                               /* 0x004B6C20 */
    void (*requests_present)(void *user_data, uint8_t *any_land,
        uint8_t *any_sea);                                              /* 0x00521A60 */
    void (*requests_scan)(void *user_data, int32_t *first_land,
        int32_t *first_sea, int32_t *land_count, int32_t *sea_count);   /* 0x00521AA0 */
    int32_t (*formation_on_ship)(void *user_data, int32_t formation);   /* 0x0040B5E0 */
    void (*calculate_figures)(void *user_data);                         /* 0x004B7C80 */
    void (*popup_open)(void *user_data, uint32_t key, uint32_t mode);   /* 0x004264D0 */
    void (*show_advisor)(void *user_data);                              /* 0x0040A0E0 */
    int32_t (*request_status)(void *user_data, int32_t row,
        int32_t *request);                                              /* 0x0044D520 */
    void (*request_dispatch)(void *user_data, int32_t request);         /* 0x0044C1A0 */
    int32_t (*nth_active_ship)(void *user_data, int32_t ordinal);       /* 0x004BC620 */
    void (*ship_return)(void *user_data, int32_t walker);               /* 0x004BC670 */
    void (*recount_naval)(void *user_data);                             /* 0x004B8AA0 */
} MilitaryOverseerActionContext;

/* 0x0040A2F0: centre the city view on the company and return to the city. */
void MilitaryOverseerGoToCompany(const MilitaryOverseerActionContext *c);
/* 0x0040A350: order the company back to its fort. */
void MilitaryOverseerReturnCompanyToFort(const MilitaryOverseerActionContext *c);
/* 0x0040A390: switch the company's kingdom service, or explain why not. */
void MilitaryOverseerToggleKingdomService(const MilitaryOverseerActionContext *c);
/* 0x0040A450: dispatch the companies on kingdom service. */
void MilitaryOverseerDispatchKingdomRequests(const MilitaryOverseerActionContext *c);
/* 0x0040A550: the button table's five-byte jump to 0x0040A450. */
void MilitaryOverseerDispatchKingdomRequestsThunk(const MilitaryOverseerActionContext *c);
/* 0x0040A560: centre the city view on the warship and return to the city. */
void MilitaryOverseerGoToShip(const MilitaryOverseerActionContext *c);
/* 0x0040A5C0: send the warship back to its dock. */
void MilitaryOverseerReturnShipToDock(const MilitaryOverseerActionContext *c);
/* 0x0040A600: switch the warship's kingdom service, or explain why not. */
void MilitaryOverseerToggleShipKingdomService(const MilitaryOverseerActionContext *c);

#endif
