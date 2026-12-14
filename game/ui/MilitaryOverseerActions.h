#pragma once

#include <stdint.h>

#include "military/LegionOrders.h"
#include "walker/RecordQueries.h"

/* Buttons of the military overseer pages (window 7). Each company row of the
   table 0x005C4CD0 (advisor 2) has three buttons whose parameter is the
   company's ordinal 1..6: go to (0x0040A2F0), return to fort (0x0040A350) and
   kingdom service (0x0040A390). The navy rows of 0x005C4F00 (advisor 3) do the
   same for warships: 0x0040A560, 0x0040A5C0 and 0x0040A600. The footer button
   0x0040A450 (0x0040A550 on the navy page jumps to it) sends the units on
   kingdom service to the open military requests. */
enum {
    MilitaryOverseerReturnCommand = 0x0e, /* command of 0x004B6C20 */
    MilitaryOverseerKingdomAdvisor = 4,   /* advisor shown by 0x0040A0E0 */
    MilitaryOverseerRequestRows = 5,
    /* Player record bytes that 0x0044D520 also tests before a troop request. */
    MilitaryOverseerPlayerLandReady = 0x4666,
    MilitaryOverseerPlayerSeaReady = 0x4665,
    MilitaryOverseerPlayerSeaReadyAlt = 0x4669,
    /* Popups opened through 0x004264D0 with the callback 0x0051F780. */
    MilitaryOverseerPopupRequestNeedsShip = 0x24, /* company on land, only sea requests */
    MilitaryOverseerPopupRequestNeedsLand = 0x26, /* company on a ship, only land requests */
    MilitaryOverseerPopupNoRequest = 0x28,
    MilitaryOverseerPopupChooseRequest = 0x66
};

typedef struct MilitaryOverseerActionContext {
    NativeLegionRecord *formations; /* 0x00BCB9C8, stride 0x90 */
    WalkerQueryRecord *walkers;     /* 0x00BCD5F8, stride 0x184 */
    int32_t *buttonParameter;             /* 0x00D3B198 */
    const int32_t *mapGridStart;         /* 0x00BCA2D8 */
    uint8_t *currentWindow;               /* 0x00E38DDA */
    uint8_t *redrawRequested;             /* 0x00E38DCA */
    const uint8_t *player;                 /* 0x00EA1870 + 0x00EAAC28 * 0x49D8 */
    const uint8_t *dispatchShown;         /* 0x005F8518 */
    int32_t *selectedRequest;             /* 0x006057E4 */
    void *userData;
    int32_t (*nthActiveFormation)(void *userData, int32_t ordinal); /* 0x004B78B0 */
    void (*focusTile)(void *userData, int32_t tile);                  /* 0x00430CD0 */
    void (*legionCommand)(void *userData, int32_t formation,
        int32_t command);                                               /* 0x004B6C20 */
    void (*requestsPresent)(void *userData, uint8_t *anyLand,
        uint8_t *anySea);                                              /* 0x00521A60 */
    void (*requestsScan)(void *userData, int32_t *firstLand,
        int32_t *firstSea, int32_t *landCount, int32_t *seaCount);   /* 0x00521AA0 */
    int32_t (*formationOnShip)(void *userData, int32_t formation);   /* 0x0040B5E0 */
    void (*calculateFigures)(void *userData);                         /* 0x004B7C80 */
    void (*popupOpen)(void *userData, uint32_t key, uint32_t mode);   /* 0x004264D0 */
    void (*showAdvisor)(void *userData);                              /* 0x0040A0E0 */
    int32_t (*requestStatus)(void *userData, int32_t row,
        int32_t *request);                                              /* 0x0044D520 */
    void (*requestDispatch)(void *userData, int32_t request);         /* 0x0044C1A0 */
    int32_t (*nthActiveShip)(void *userData, int32_t ordinal);       /* 0x004BC620 */
    void (*shipReturn)(void *userData, int32_t walker);               /* 0x004BC670 */
    void (*recountNaval)(void *userData);                             /* 0x004B8AA0 */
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
