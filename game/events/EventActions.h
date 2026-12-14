#pragma once

#include "commerce/EmpireQueries.h"
#include "events/EventQueries.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum RequestState {
    RequestNormal = 0,
    RequestOverdue = 1,
    RequestDispatched = 2,
    RequestDispatchedLate = 3,
    RequestIgnored = 4,
    RequestReceived = 5,
    RequestTroopsReturn = 6,
    RequestTroopsReturnTooLate = 7,
    RequestFinished = 8
};

enum RequestSubtype {
    RequestGeneric = 0,
    RequestTroops = 1,
    RequestFestival = 3,
    RequestConstruction = 4,
    RequestFamine = 5,
    RequestCityInTrouble = 6
};

enum EventPlayerCell {
    /* Byte offsets in the player record (stride 0x49D8). */
    EventPlayerRecordSize = 0x49D8,
    EventPlayerTreasury = 0x000C,             /* int32 */
    EventPlayerHealth = 0x0018,               /* int32 */
    EventPlayerExitPoint = 0x2784,           /* int32 grid offset */
    EventPlayerWagesKingdom = 0x2C0C,        /* int32 */
    EventPlayerSeaRoutes = 0x447C,           /* int16 */
    EventPlayerLandRoutes = 0x447E,          /* int16 */
    EventPlayerSeaTradeProblem = 0x4480,    /* int16 months */
    EventPlayerLandTradeProblem = 0x4482,   /* int16 months */
    EventPlayerIgnoredRequestPenalty = 0x4588, /* int32 */
    EventPlayerStored = 0x48F0                /* int32[36] */
};

/* The native actions are thiscall methods of the event record; every
 * callback below is the one native callee it names. Thiscall callees
 * take the event as their first C argument. */
typedef struct EventActionContext {
    uint8_t *players;                      /* 0x00EA1870, stride 0x49D8 */
    const int32_t *currentPlayer;         /* 0x00EAAC28 */
    int32_t *eventPopup;                  /* 0x00E950DC */
    const int32_t *currentYear;           /* 0x0078D7BC */
    const int32_t *currentMonth;          /* 0x0078D7C0 */
    const int16_t *scenarioStartYear;    /* 0x007848D8 */
    int32_t *currentRequest;              /* 0x006057E4 */
    int32_t *tradePrices;                 /* 0x005D2C48, {buy, sell} rows */
    int32_t *tradeRouteLimits;           /* 0x0077646C, [route * 36 + resource] */
    EmpireCityRecord *cities;       /* 0x0077DE00 */
    EmpireObjectRecord *objects;    /* 0x0077F748 */
    const uint8_t *climate;                /* 0x00784CB0, low BYTE */
    const uint8_t *potteryTutorialSet;   /* 0x007027C0 */
    const int8_t *missionId;              /* 0x00E38EA8 */
    const int32_t *potteryTutorialMission; /* 0x00579590 */
    const int32_t *customScenario;        /* 0x00E38EBC */
    bool (*isDue)(void *userData, const ScenarioEvent *event,
        int32_t any);                                              /* 0x0044D680 */
    ScenarioEvent *(*eventById)(void *userData,
        int32_t eventId);                                         /* 0x0044C0D0 */
    int16_t (*announcementText)(void *userData,
        const ScenarioEvent *event);                        /* 0x0044F660 */
    void (*buildPayload)(void *userData, const ScenarioEvent *event,
        int16_t *phrases);                                         /* 0x0044E6F0 */
    void (*postMessage)(void *userData, int32_t type, int32_t parameter1,
        int32_t parameter2, const int16_t *phrases, uint8_t forcePopup); /* 0x004E0CF0 */
    bool (*isChainTarget)(void *userData, const ScenarioEvent *event,
        int32_t targetId);                                        /* 0x004496D0 */
    int32_t (*reasonPhrase)(void *userData,
        const ScenarioEvent *event, int32_t action);         /* 0x0044FD30 */
    void (*chainEvent)(void *userData, ScenarioEvent *event,
        int32_t targetId, int32_t phrase);                        /* 0x0044C490 */
    int32_t (*monthsRemaining)(void *userData,
        const ScenarioEvent *event);                        /* 0x0044D750 */
    int32_t (*monthsUntilDue)(void *userData,
        const ScenarioEvent *event);                        /* 0x0044C9A0 */
    int32_t (*travelMonths)(void *userData,
        const ScenarioEvent *event);                        /* 0x0044C110 */
    int32_t (*troopsDispatched)(void *userData, int32_t eventId); /* 0x00446260 */
    void (*recallLegions)(void *userData, int32_t eventId);     /* 0x004B8690 */
    void (*changeKingdom)(void *userData, int32_t amount);       /* 0x004E96C0 */
    void (*changeHealth)(void *userData, int32_t amount);        /* 0x004E85D0 */
    int32_t (*templeWageBonus)(void *userData);                 /* 0x004C38F0 */
    void (*setTutorialFlag)(void *userData, int32_t flag);      /* 0x00417AE0 */
    int32_t (*destroyFirstBuilding)(void *userData,
        int32_t buildingType);                                    /* 0x00469F80 */
    int32_t (*cityForTradeRoute)(void *userData, int32_t route); /* 0x004449D0 */
    int32_t (*tradeRouteOpen)(void *userData, int32_t route);   /* 0x00444980 */
    uint16_t (*objectCityImage)(void *userData, int32_t object); /* 0x004425C0 */
    int32_t (*objectSellsResource)(void *userData, int32_t object,
        int32_t resource);                                         /* 0x00443000 */
    int32_t (*objectBuysResource)(void *userData, int32_t object,
        int32_t resource);                                         /* 0x00443040 */
    void (*tradeStatusUpdate)(void *userData, int32_t resource); /* 0x005599C0 */
    void (*startLocusts)(void *userData);                        /* 0x004E6EB0 */
    void (*frogPlague)(void *userData, int32_t amount);          /* 0x004E70B0 */
    void (*hailstorm)(void *userData);                            /* 0x004E6ED0 */
    void (*bloodRiver)(void *userData, int32_t amount);          /* 0x004E7200 */
    void (*crimeWave)(void *userData, int32_t amount);           /* 0x00469C60 */
    void (*mummies)(void *userData, int32_t amount);              /* 0x004E7AC0 */
    void (*processFlood)(void *userData, ScenarioEvent *event,
        int32_t quality);                                          /* 0x0044E7B0 */
    void (*processGift)(void *userData, ScenarioEvent *event); /* 0x0044E890 */
    void *userData;
} EventActionContext;

void EventProcess(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessReputationIncrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessReputationDecrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessTroopsRequest(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessRequest(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessDemandIncrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessDemandDecrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessPriceIncrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessPriceDecrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessSeaTradeProblem(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessLandTradeProblem(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessWageIncrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessWageDecrease(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessContaminatedWater(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessGoldMineCollapse(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessClayPitFlood(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessLocusts(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessFrogs(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessHailstorm(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessBloodRiver(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessCrimeWave(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessMummies(EventActionContext *context,
    ScenarioEvent *event); /* 0x0044E230 */
void EventProcessCityStatusChange(EventActionContext *context,
    ScenarioEvent *event);
void EventProcessMessage(EventActionContext *context,
    ScenarioEvent *event);
void EventInvasionCalledOff(ScenarioEvent *event);
