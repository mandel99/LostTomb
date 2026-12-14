#pragma once

#include "commerce/EmpireQueries.h"
#include "events/EventQueries.h"
#include "ui/WindowDrawOperations.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"
#include "military/FormationRecord.h"


/* Scenario request list 0x00785D70 walked through 0x0044BAF0 (thiscall). */
typedef struct RequestListOperations {
    void *userData;
    const ScenarioEvent *(*next)(void *, const ScenarioEvent *previous);   /* 0x0044BAF0 */
    uint8_t (*isEnabled)(void *, const ScenarioEvent *request);      /* 0x0044D4C0 */
} RequestListOperations;

/* Native 0x00521AA0: first id and count of enabled troop requests that
   travel by sea (routes 0..49 of kind EmpireRouteSea) or by land. */
void MilitaryRequestsScan(const RequestListOperations *requests,
    const EmpireRoute *routes, int32_t *firstByLand, int32_t *firstBySea,
    int32_t *countByLand, int32_t *countBySea);
/* Native 0x00521A60: report whether any of each kind exist. */
void MilitaryRequestsPresent(const RequestListOperations *requests,
    const EmpireRoute *routes, uint8_t *anyByLand, uint8_t *anyBySea);

typedef struct MilitaryAdvisorContext {
    const WindowGlobals *g;
    const WindowDrawOperations *o;
    const RequestListOperations *requests;
    const EmpireRoute *routes;        /* 0x00776FB0 */
    const CityRecord *players;           /* 0x00EA1870 */
    const uint32_t *currentPlayer;   /* 0x00EAAC28 */
    FormationRecord *formations;              /* 0x00BCB9C8, stride 0x90 */
    int32_t *formationCount;         /* 0x00F53DD4 */
    const int32_t *portraitImage;    /* 0x00F5681C */
    const int32_t *bulletImage;      /* 0x00F5690C */
    const int32_t *standardImage, *shipStandardImage; /* 0x00F56814/0x00F56434 */
    const int32_t *buttonImage;      /* 0x00F56834 */
    const int32_t *moraleImage;      /* 0x00F5642C */
    const int32_t *footerImage;      /* 0x00F5643C */
    const char *spaceText; /* 0x0057C048 " " */
    const int16_t *returnRect, *recallRect; /* 0x005C4EC8/0x005C4EE4 */
    uint8_t *recallShown;            /* 0x005F8518 */
    /* Navy page. */
    WalkerRecord *walkers;                 /* 0x00BCD5F8, stride 0x184 */
    const BuildingRecord *buildings;         /* 0x007999D8, stride 0x108 */
    int32_t *shipCount;              /* 0x00F53DD0 */
    const int32_t *shipImage;        /* 0x00F56694 */
    int32_t *waterX, *waterY;       /* 0x00D3B4E4/0x00D3B4E0 */
    const int16_t *navyReturnRect, *navyRecallRect; /* 0x005C50F8/0x005C5114 */
    void *userData;
    int32_t (*activeFormationCount)(void *);              /* 0x004B78F0 */
    int32_t (*nthActiveFormation)(void *, int32_t index); /* 0x004B78B0 */
    int32_t (*formationOnShip)(void *, int32_t formation);/* 0x0040B5E0 */
    int32_t (*invasionRunning)(void *);                    /* 0x00446610 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value, int32_t x,
        int32_t y, int32_t font, uint16_t color);           /* 0x004CCC30 */
    void (*multiline)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, uint16_t color, int32_t originX,
        int32_t originY);                                  /* 0x004D6160 */
    int32_t (*nthShip)(void *, int32_t index);             /* 0x004BC620 */
    int32_t (*crewText)(void *, int32_t walker);           /* 0x0050FC70 */
    int32_t (*hullText)(void *, int32_t walker);           /* 0x0050FC10 */
    void (*waterTileNextTo)(void *, int32_t x, int32_t y, int32_t size); /* 0x004806C0 */
} MilitaryAdvisorContext;

/* Native 0x00521B50: military advisor page (group 0x33). */
void MilitaryAdvisorDraw(const MilitaryAdvisorContext *c);
/* Native 0x00522A60: focus borders of the legion buttons and footer buttons. */
void MilitaryAdvisorDrawForeground(const MilitaryAdvisorContext *c);
/* Native 0x00522D80: ship stands on the water tile next to its home dock
   (D3B4E4/E0 are preserved around 0x004806C0). */
uint8_t NavyAdvisorShipIsDocked(
    const MilitaryAdvisorContext *c, int32_t walker);
/* Native 0x00522E10 (navy advisor page) and 0x00523BB0 (its foreground). */
void NavyAdvisorDraw(const MilitaryAdvisorContext *c);
void NavyAdvisorDrawForeground(const MilitaryAdvisorContext *c);
